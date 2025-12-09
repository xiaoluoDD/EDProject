#include "ed2linewidget.h"
#include <QFont>
#include <QPalette>
#include <QTimer>
#include "logger.h"

ED2LineWidget::ED2LineWidget(QWidget *parent)
    : QWidget(parent)
    , m_mainLayout(nullptr)
    , m_currentHighlightPosition(-1)
    , m_runningLightEnabled(true)
{
    // 创建流水灯定时器
    m_runningLightTimer = new QTimer(this);
    m_runningLightTimer->setInterval(1000);  // 每秒触发一次
    connect(m_runningLightTimer, &QTimer::timeout, this, &ED2LineWidget::onRunningLightTimer);
    
    setupUI();
    clearAllData();
    
    // 延迟启动流水灯，确保UI完全初始化
    QTimer::singleShot(500, this, [this]() {
        startRunningLight();
    });
}

void ED2LineWidget::setupUI()
{
    // 设置Widget样式
    setFixedHeight(200);  // 保持高度以适应4宫格布局
    setStyleSheet("QWidget { background-color: #f0f0f0; border: 2px solid #333; border-radius: 5px; }");
    
    // 创建主布局 - 使用垂直布局来容纳两行
    QVBoxLayout *mainVerticalLayout = new QVBoxLayout(this);
    mainVerticalLayout->setSpacing(5);
    mainVerticalLayout->setContentsMargins(10, 10, 10, 10);
    
    // 创建第一行布局（上排）
    QHBoxLayout *topRowLayout = new QHBoxLayout();
    topRowLayout->setSpacing(2);  // 减小间距以适应更多标签
    
    // 创建第二行布局（下排）
    QHBoxLayout *bottomRowLayout = new QHBoxLayout();
    bottomRowLayout->setSpacing(2);  // 减小间距以适应更多标签
    
    // 创建出口标签（左上角）
    m_exitLabel = new QLabel("ED生产线\n出口", this);
    m_exitLabel->setFixedSize(80, 80);  // 减小尺寸
    m_exitLabel->setStyleSheet("QLabel { background-color: #ff6b6b; color: white; border: 2px solid #333; border-radius: 5px; font-weight: bold; font-size: 10px; }");
    m_exitLabel->setAlignment(Qt::AlignCenter);
    topRowLayout->addWidget(m_exitLabel);
    
    // 创建上排15个位置标签（位置0-14）
    for (int i = 0; i < 15; ++i) {
        m_positionLabels[i] = new QLabel("", this);
        m_positionLabels[i]->setFixedSize(50, 80);  // 变细以适应更多位置
        m_positionLabels[i]->setStyleSheet("QLabel { background-color: #e0e0e0; border: 2px solid #999; border-radius: 5px; font-weight: bold; font-size: 8px; }");
        m_positionLabels[i]->setAlignment(Qt::AlignCenter);
        m_positionLabels[i]->setWordWrap(true);
        // 启用鼠标跟踪以支持双击
        m_positionLabels[i]->setMouseTracking(true);
        // 存储位置索引
        m_positionLabels[i]->setProperty("positionIndex", i);
        topRowLayout->addWidget(m_positionLabels[i]);
    }
    
    // 上排右侧空白
    topRowLayout->addStretch();
    
    // 创建入口标签（下排最左边）
    m_entryLabel = new QLabel("ED生产线\n入口", this);
    m_entryLabel->setFixedSize(80, 80);  // 减小尺寸
    m_entryLabel->setStyleSheet("QLabel { background-color: #4ecdc4; color: white; border: 2px solid #333; border-radius: 5px; font-weight: bold; font-size: 10px; }");
    m_entryLabel->setAlignment(Qt::AlignCenter);
    bottomRowLayout->addWidget(m_entryLabel);
    
    // 创建下排15个位置标签（位置15-29）
    // 下排需要倒序排列以形成U型流动
    for (int i = 29; i >= 15; --i) {  // 倒序添加
        m_positionLabels[i] = new QLabel("", this);
        m_positionLabels[i]->setFixedSize(50, 80);  // 变细以适应更多位置
        m_positionLabels[i]->setStyleSheet("QLabel { background-color: #e0e0e0; border: 2px solid #999; border-radius: 5px; font-weight: bold; font-size: 8px; }");
        m_positionLabels[i]->setAlignment(Qt::AlignCenter);
        m_positionLabels[i]->setWordWrap(true);
        // 启用鼠标跟踪以支持双击
        m_positionLabels[i]->setMouseTracking(true);
        // 存储位置索引
        m_positionLabels[i]->setProperty("positionIndex", i);
        bottomRowLayout->addWidget(m_positionLabels[i]);
    }
    
    // 下排右侧空白
    bottomRowLayout->addStretch();
    
    // 将两行布局添加到主布局
    mainVerticalLayout->addLayout(topRowLayout);
    mainVerticalLayout->addLayout(bottomRowLayout);
}

void ED2LineWidget::addDataAtEntry(const QString &modelType, int quantity, const QString &color)
{
    qCInfo(logED2) << QString("ED2线入口添加数据 - 车型:%1, 数量:%2, 颜色:%3").arg(modelType).arg(quantity).arg(color);
    
    // 检查出口位置（位置0）是否有数据，如果有则先取出
    if (!m_positionData[0].isEmpty) {
        qCInfo(logED2) << "出口位置有数据，先移除出口数据";
        // 如果出口位置有数据，先移除出口的数据（会发出dataExited信号）
        removeDataAtExit();
    } else {
        // 检查是否所有位置都已满
        bool allFull = true;
        for (int i = 0; i < 30; ++i) {
            if (m_positionData[i].isEmpty) {
                allFull = false;
                break;
            }
        }
        
        if (allFull) {
            qCInfo(logED2) << "所有位置已满，先移除出口数据";
            // 如果所有位置都满了，先移除出口的数据
            removeDataAtExit();
        }
    }
    
    // U型布局的数据流动：入口(29) → 28→27→...→15 → 14→13→...→1 → 出口(0)
    // 入口在下排最左边（位置29），出口在上排最左边（位置0）
    // 将所有数据向前移动一格（从位置29向位置0移动）
    moveDataForward();
    
    // 在入口位置（位置29，下排最左边）添加新数据
    m_positionData[29] = PositionData(modelType, quantity, color, "正常");  // 默认状态为正常
    updateLabelDisplay(m_positionLabels[29], modelType, quantity, color, "正常");
    
    qCInfo(logED2) << QString("数据已添加到ED2线入口位置");
    
    // 输出调试信息
    qCInfo(logED2) << "当前所有位置状态:";
    for (int i = 0; i < 30; ++i) {
        if (!m_positionData[i].isEmpty) {
            qCInfo(logED2) << QString("位置%1: %2, 数量:%3").arg(i).arg(m_positionData[i].modelType).arg(m_positionData[i].quantity);
        } else {
            qCInfo(logED2) << QString("位置%1: 空").arg(i);
        }
    }
}

bool ED2LineWidget::removeDataAtExit()
{
    // 在U型布局中，出口是位置0（上排最左边）
    if (!m_positionData[0].isEmpty) {
        // 先保存要发出的数据
        QString modelType = m_positionData[0].modelType;
        QString quantity = QString::number(m_positionData[0].quantity);
        
        qCInfo(logED2) << QString("ED2线出口数据移除 - 车型:%1, 数量:%2")
                       .arg(modelType).arg(quantity);
        
        // 先清空出口位置的数据
        m_positionData[0] = PositionData(); // 使用默认构造函数清空所有字段
        m_positionLabels[0]->setText("");
        updateLabelStyle(m_positionLabels[0], 0);
        
        qCInfo(logED2) << "ED2线出口数据已移除";
        
        // 最后发出数据退出信号
        emit dataExited(modelType, quantity);
        
        return true;
    } else {
        qCInfo(logED2) << "ED2线出口位置为空，无法移除数据";
        return false;
    }
}

bool ED2LineWidget::removeDataAtExitWithModelMatch(const QString &modelName)
{
    qCInfo(logED2) << QString("开始查找匹配车型 - 目标车型:%1").arg(modelName);
    
    // 从出口位置（位置0）开始，依次往回查找（向位置29方向）
    // 跳过异常状态，找到第一个正常状态的车型位置（无论是否匹配）
    int firstNormalPosition = -1;
    for (int i = 0; i < 30; ++i) {
        if (!m_positionData[i].isEmpty) {
            // 检查状态：如果是异常，跳过继续查找
            if (m_positionData[i].status == "异常") {
                qCInfo(logED2) << QString("位置%1的车型%2状态为异常，跳过").arg(i).arg(m_positionData[i].modelType);
                continue;
            }
            
            // 找到第一个正常状态的车型位置（无论是否匹配）
            firstNormalPosition = i;
            qCInfo(logED2) << QString("找到第一个正常状态的车型 - 位置:%1, 车型:%2, 数量:%3")
                           .arg(i).arg(m_positionData[i].modelType).arg(m_positionData[i].quantity);
            break;
        }
    }
    
    // 如果没有找到正常状态的车型
    if (firstNormalPosition == -1) {
        qCWarning(logED2) << QString("未找到正常状态的车型 - 目标车型:%1").arg(modelName);
        return false;
    }
    
    // 检查第一个正常状态的车型是否匹配
    bool isMatched = (m_positionData[firstNormalPosition].modelType == modelName);
    
    if (!isMatched) {
        // 不匹配，返回false，让MainWindow弹窗提示
        qCWarning(logED2) << QString("第一个正常状态的车型不匹配 - 位置:%1, 实际车型:%2, 目标车型:%3")
                          .arg(firstNormalPosition).arg(m_positionData[firstNormalPosition].modelType).arg(modelName);
        return false;
    }
    
    // 匹配成功，先出掉匹配位置之前的所有异常车型（从位置0到firstNormalPosition-1）
    for (int i = 0; i < firstNormalPosition; ++i) {
        if (!m_positionData[i].isEmpty && m_positionData[i].status == "异常") {
            QString modelType = m_positionData[i].modelType;
            QString quantity = QString::number(m_positionData[i].quantity);
            
            qCInfo(logED2) << QString("先出掉异常车型 - 位置:%1, 车型:%2, 数量:%3")
                           .arg(i).arg(modelType).arg(quantity);
            
            // 清空当前位置的数据（不向前移动）
            m_positionData[i] = PositionData();
            m_positionLabels[i]->setText("");
            updateLabelStyle(m_positionLabels[i], i);
            
            // 发出数据退出信号（异常车型，传递"异常"状态）
            emit dataExitedWithStatus(modelType, quantity, "异常");
        }
    }
    
    // 然后出掉匹配的正常车型
    QString modelType = m_positionData[firstNormalPosition].modelType;
    QString quantity = QString::number(m_positionData[firstNormalPosition].quantity);
    
    qCInfo(logED2) << QString("出掉匹配的正常车型 - 位置:%1, 车型:%2, 数量:%3")
                   .arg(firstNormalPosition).arg(modelType).arg(quantity);
    
    // 清空匹配位置的数据（不向前移动）
    m_positionData[firstNormalPosition] = PositionData();
    m_positionLabels[firstNormalPosition]->setText("");
    updateLabelStyle(m_positionLabels[firstNormalPosition], firstNormalPosition);
    
    qCInfo(logED2) << QString("位置%1的数据已移除，不向前移动").arg(firstNormalPosition);
    
    // 发出数据退出信号（匹配的正常车型，传递"取出"状态）
    emit dataExitedWithStatus(modelType, quantity, "取出");
    
    return true;
}

void ED2LineWidget::clearAllData()
{
    for (int i = 0; i < 30; ++i) {
        m_positionData[i].isEmpty = true;
        m_positionLabels[i]->setText("");
        updateLabelStyle(m_positionLabels[i], i);
    }
}

QList<::PositionData> ED2LineWidget::getPositionData() const
{
    QList<::PositionData> data;
    for (int i = 0; i < 30; ++i) {
        ::PositionData posData;
        posData.position = i;
        posData.modelType = m_positionData[i].modelType;
        posData.quantity = m_positionData[i].quantity;
        posData.color = m_positionData[i].color;
        posData.isEmpty = m_positionData[i].isEmpty;
        // 使用实际的状态，如果为空则默认为"正常"
        posData.status = m_positionData[i].status.isEmpty() ? "正常" : m_positionData[i].status;
        data.append(posData);
    }
    return data;
}

void ED2LineWidget::setPositionData(const QList<::PositionData> &data)
{
    // 清空现有数据
    clearAllData();
    
    // 设置新数据
    for (const ::PositionData &posData : data) {
        if (!posData.isEmpty && posData.position >= 0 && posData.position < 30) {
            QString status = posData.status.isEmpty() ? "正常" : posData.status;
            // 使用包含status的构造函数
            m_positionData[posData.position] = PositionData(posData.modelType, posData.quantity, posData.color, status);
            updateLabelDisplay(m_positionLabels[posData.position], posData.modelType, posData.quantity, posData.color, status);
        }
    }
}

// 更新指定位置的数据
void ED2LineWidget::updatePositionData(int position, const QString &modelType, int quantity, const QString &color, const QString &status)
{
    if (position >= 0 && position < 30) {
        QString actualStatus = status.isEmpty() ? "正常" : status;
        // 使用包含status的构造函数
        m_positionData[position] = PositionData(modelType, quantity, color, actualStatus);
        m_positionData[position].isEmpty = false;
        updateLabelDisplay(m_positionLabels[position], modelType, quantity, color, actualStatus);
        qCInfo(logED2) << QString("位置%1数据已更新 - 车型:%2, 数量:%3, 状态:%4").arg(position).arg(modelType).arg(quantity).arg(actualStatus);
    }
}

// 清空指定位置的数据
void ED2LineWidget::clearPositionData(int position)
{
    if (position >= 0 && position < 30) {
        m_positionData[position] = PositionData();  // 使用默认构造函数清空
        m_positionLabels[position]->setText("");
        updateLabelStyle(m_positionLabels[position], position);
        qCInfo(logED2) << QString("位置%1数据已清空").arg(position);
    }
}

void ED2LineWidget::moveDataRight()
{
    // 从右到左移动数据（从出口向入口方向）
    for (int i = 29; i > 0; --i) {
        m_positionData[i] = m_positionData[i - 1];  // 移动数据（包括status字段）
        if (!m_positionData[i].isEmpty) {
            // 使用实际的状态，而不是硬编码
            QString status = m_positionData[i].status.isEmpty() ? "正常" : m_positionData[i].status;
            updateLabelDisplay(m_positionLabels[i], m_positionData[i].modelType, m_positionData[i].quantity, m_positionData[i].color, status);
        } else {
            m_positionLabels[i]->setText("");
            updateLabelStyle(m_positionLabels[i], i);
        }
    }
    
    // 清空最左边的位置
    m_positionData[0] = PositionData();  // 使用默认构造函数清空所有字段（包括status）
    m_positionLabels[0]->setText("");
    updateLabelStyle(m_positionLabels[0], 0);
}

void ED2LineWidget::moveDataForward()
{
    // U型布局的数据流动：入口(29) → 28→27→...→15 → 14→13→...→1 → 出口(0)
    // 入口在下排最左边（位置29），出口在上排最左边（位置0）
    // 数据从入口向出口移动：29→28→27→...→15→14→13→...→1→0
    
    // 从出口位置（位置0）开始，向前移动数据（从位置1到位置29）
    for (int i = 0; i < 29; ++i) {
        m_positionData[i] = m_positionData[i + 1];  // 移动数据（包括status字段）
        if (!m_positionData[i].isEmpty) {
            // 使用实际的状态，而不是硬编码
            QString status = m_positionData[i].status.isEmpty() ? "正常" : m_positionData[i].status;
            updateLabelDisplay(m_positionLabels[i], m_positionData[i].modelType, m_positionData[i].quantity, m_positionData[i].color, status);
        } else {
            m_positionLabels[i]->setText("");
            updateLabelStyle(m_positionLabels[i], i);
        }
    }
    
    // 清空入口位置（位置29），为新数据做准备
    m_positionData[29] = PositionData();  // 使用默认构造函数清空所有字段（包括status）
    m_positionLabels[29]->setText("");
    updateLabelStyle(m_positionLabels[29], 29);
}

void ED2LineWidget::updateLabelDisplay(QLabel *label, const QString &modelType, int quantity, const QString &color, const QString &status)
{
    QString displayText = getDisplayText(modelType, quantity, status);
    label->setText(displayText);
    
    // 获取位置索引
    int position = label->property("positionIndex").toInt();
    
    // 使用updateLabelStyle来更新样式，它会考虑流水灯高亮
    updateLabelStyle(label, position);
}

QString ED2LineWidget::getDisplayText(const QString &modelType, int quantity, const QString &status) const
{
    // 如果状态为异常，在车型名称下方显示"异常"
    if (status == "异常") {
        return QString("%1\n异常").arg(modelType);
    }
    return modelType;  // 正常状态只显示车型名称
}

void ED2LineWidget::updateLineLabels(const QString &lineName)
{
    // 更新入口和出口标签，统一使用一个生产线名称
    QString displayName = lineName.isEmpty() ? "ED生产线" : lineName;
    m_entryLabel->setText(QString("%1\n入口").arg(displayName));
    m_exitLabel->setText(QString("%1\n出口").arg(displayName));
    
    qCInfo(logED2) << QString("生产线标签已更新 - 生产线名称:%1").arg(displayName);
}

void ED2LineWidget::mouseDoubleClickEvent(QMouseEvent *event)
{
    // 查找被双击的标签
    for (int i = 0; i < 30; ++i) {
        if (m_positionLabels[i] && m_positionLabels[i]->geometry().contains(event->pos())) {
            // 允许空白位置也能编辑
            qCInfo(logED2) << QString("位置%1被双击，触发编辑").arg(i);
            emit positionDoubleClicked(i);
            return;
        }
    }
    
    // 如果没有点击到位置标签，调用基类方法
    QWidget::mouseDoubleClickEvent(event);
}

// 流水灯相关方法
void ED2LineWidget::startRunningLight()
{
    if (m_runningLightEnabled && !m_runningLightTimer->isActive()) {
        m_currentHighlightPosition = 29;  // 从位置29（入口）开始
        updateRunningLight();
        m_runningLightTimer->start();
        qCInfo(logED2) << "流水灯已启动，从入口开始";
    }
}

void ED2LineWidget::stopRunningLight()
{
    if (m_runningLightTimer->isActive()) {
        m_runningLightTimer->stop();
        // 清除当前高亮
        if (m_currentHighlightPosition >= 0 && m_currentHighlightPosition < 30) {
            updateLabelStyle(m_positionLabels[m_currentHighlightPosition], m_currentHighlightPosition);
        }
        m_currentHighlightPosition = -1;
        qCInfo(logED2) << "流水灯已停止";
    }
}

void ED2LineWidget::setRunningLightEnabled(bool enabled)
{
    m_runningLightEnabled = enabled;
    if (enabled) {
        startRunningLight();
    } else {
        stopRunningLight();
    }
}

void ED2LineWidget::onRunningLightTimer()
{
    if (!m_runningLightEnabled) {
        return;
    }
    
    // 移动到下一个位置（从入口向出口方向，即递减）
    m_currentHighlightPosition--;
    
    // 如果小于位置0，循环回到位置29（入口）
    if (m_currentHighlightPosition < 0) {
        m_currentHighlightPosition = 29;
    }
    
    // 更新高亮显示
    updateRunningLight();
}

void ED2LineWidget::updateRunningLight()
{
    // 清除所有位置的高亮
    for (int i = 0; i < 30; ++i) {
        if (m_positionLabels[i]) {
            updateLabelStyle(m_positionLabels[i], i);
        }
    }
}

QString ED2LineWidget::getNormalStyleSheet(int position) const
{
    // 根据位置数据获取正常状态的样式表
    const PositionData &data = m_positionData[position];
    
    if (!data.isEmpty) {
        // 有数据的位置
        QString baseColor = data.color;
        QString borderColor = "#999";
        QString textColor = "#333";
        
        // 如果状态为异常，使用红色背景
        if (data.status == "异常") {
            baseColor = "#ff6b6b";
            textColor = "white";
        } else {
            // 根据背景色亮度调整文字颜色
            QColor qBgColor(baseColor);
            textColor = qBgColor.lightness() > 128 ? "#333" : "white";
        }
        
        return QString("QLabel { background-color: %1; color: %2; border: 2px solid %3; border-radius: 5px; font-weight: bold; font-size: 8px; }")
               .arg(baseColor).arg(textColor).arg(borderColor);
    } else {
        // 空位置
        return "QLabel { background-color: #e0e0e0; border: 2px solid #999; border-radius: 5px; font-weight: bold; font-size: 8px; }";
    }
}

QString ED2LineWidget::getHighlightStyleSheet(int position) const
{
    // 获取高亮状态的样式表（加粗的黄色边框）
    const PositionData &data = m_positionData[position];
    
    if (!data.isEmpty) {
        // 有数据的位置
        QString baseColor = data.color;
        QString textColor = "#333";
        
        // 如果状态为异常，使用红色背景
        if (data.status == "异常") {
            baseColor = "#ff6b6b";
            textColor = "white";
        } else {
            // 根据背景色亮度调整文字颜色
            QColor qBgColor(baseColor);
            textColor = qBgColor.lightness() > 128 ? "#333" : "white";
        }
        
        return QString("QLabel { background-color: %1; color: %2; border: 4px solid #FFD700; border-radius: 5px; font-weight: bold; font-size: 8px; }")
               .arg(baseColor).arg(textColor);
    } else {
        // 空位置
        return "QLabel { background-color: #e0e0e0; border: 4px solid #FFD700; border-radius: 5px; font-weight: bold; font-size: 8px; }";
    }
}

void ED2LineWidget::updateLabelStyle(QLabel *label, int position)
{
    if (!label || position < 0 || position >= 30) {
        return;
    }
    
    // 如果当前是高亮位置，使用高亮样式
    if (position == m_currentHighlightPosition && m_runningLightEnabled) {
        QString style = getHighlightStyleSheet(position);
        label->setStyleSheet(style);
    } else {
        // 否则使用正常样式
        QString style = getNormalStyleSheet(position);
        label->setStyleSheet(style);
    }
}
