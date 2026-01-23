#include "ed2linewidget.h"
#include <QFont>
#include <QPalette>
#include <QPixmap>
#include "logger.h"

ED2LineWidget::ED2LineWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    clearAllData();
}

void ED2LineWidget::setupUI()
{
    // 设置Widget样式
    setFixedHeight(200);  // 保持高度以适应4宫格布局
    setStyleSheet("QWidget { background-color: #f0f0f0; border: 2px solid #333; border-radius: 5px; }");
    
    // 创建主布局 - 水平布局，左侧是两行布局，右侧是方向标签
    QHBoxLayout *mainHorizontalLayout = new QHBoxLayout(this);
    mainHorizontalLayout->setSpacing(5);
    mainHorizontalLayout->setContentsMargins(10, 10, 10, 10);
    
    // 创建左侧的垂直布局来容纳两行
    QVBoxLayout *leftVerticalLayout = new QVBoxLayout();
    leftVerticalLayout->setSpacing(5);
    leftVerticalLayout->setContentsMargins(0, 0, 0, 0);
    
    // 创建第一行布局（上排）
    QHBoxLayout *topRowLayout = new QHBoxLayout();
    topRowLayout->setSpacing(2);  // 减小间距以适应更多标签
    
    // 创建第二行布局（下排）
    QHBoxLayout *bottomRowLayout = new QHBoxLayout();
    bottomRowLayout->setSpacing(2);  // 减小间距以适应更多标签
    
    // 创建出口标签（左上角）- 使用图片
    m_exitLabel = new QLabel(this);
    m_exitLabel->setFixedSize(50, 80);
    m_exitLabel->setStyleSheet("QLabel { border: none; background: transparent; }");  // 无边框，透明背景
    QPixmap exitPixmap(":/img/biluout.png");
    if (!exitPixmap.isNull()) {
        m_exitLabel->setPixmap(exitPixmap.scaled(50, 80, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        // 如果图片加载失败，使用默认样式（无边框）
        m_exitLabel->setStyleSheet("QLabel { background-color: #ff6b6b; border: none; border-radius: 5px; }");
    }
    m_exitLabel->setAlignment(Qt::AlignCenter);
    m_exitLabel->setScaledContents(true);
    topRowLayout->addWidget(m_exitLabel);
    
    // 创建上排22个位置标签（位置0-21）
    for (int i = 0; i < 22; ++i) {
        m_positionLabels[i] = new QLabel("", this);
        m_positionLabels[i]->setFixedSize(40, 80);  // 变窄以适应更多位置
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
    
    // 创建入口标签（下排最左边）- 使用图片
    m_entryLabel = new QLabel(this);
    m_entryLabel->setFixedSize(50, 80);
    m_entryLabel->setStyleSheet("QLabel { border: none; background: transparent; }");  // 无边框，透明背景
    QPixmap entryPixmap(":/img/bluein.png");
    if (!entryPixmap.isNull()) {
        m_entryLabel->setPixmap(entryPixmap.scaled(50, 80, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        // 如果图片加载失败，使用默认样式（无边框）
        m_entryLabel->setStyleSheet("QLabel { background-color: #4ecdc4; border: none; border-radius: 5px; }");
    }
    m_entryLabel->setAlignment(Qt::AlignCenter);
    m_entryLabel->setScaledContents(true);
    bottomRowLayout->addWidget(m_entryLabel);
    
    // 创建下排22个位置标签（位置22-43）
    // 下排需要倒序排列以形成U型流动
    for (int i = 43; i >= 22; --i) {  // 倒序添加
        m_positionLabels[i] = new QLabel("", this);
        m_positionLabels[i]->setFixedSize(40, 80);  // 变窄以适应更多位置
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
    
    // 将两行布局添加到左侧垂直布局
    leftVerticalLayout->addLayout(topRowLayout);
    leftVerticalLayout->addLayout(bottomRowLayout);
    
    // 将左侧垂直布局添加到主水平布局
    mainHorizontalLayout->addLayout(leftVerticalLayout);
    
    // 创建方向标签（最右侧，横跨两行）
    m_directionLabel = new QLabel(this);
    m_directionLabel->setFixedSize(30, 170);  // 宽度缩小到30，高度 = 2*80 + 5(间距) = 165，取170
    m_directionLabel->setStyleSheet("QLabel { border: none; background: transparent; }");  // 无边框，透明背景
    QPixmap directionPixmap(":/img/zhejiantou.png");
    if (!directionPixmap.isNull()) {
        m_directionLabel->setPixmap(directionPixmap.scaled(30, 170, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        // 如果图片加载失败，使用默认样式（无边框）
        m_directionLabel->setStyleSheet("QLabel { background-color: #e0e0e0; border: none; border-radius: 5px; }");
    }
    m_directionLabel->setAlignment(Qt::AlignCenter);
    m_directionLabel->setScaledContents(true);
    // 创建一个包装布局，添加上边距以向下移动标签，使其与两行对齐
    QVBoxLayout *directionWrapperLayout = new QVBoxLayout();
    directionWrapperLayout->setContentsMargins(0, 0, 0, 0);
    directionWrapperLayout->setSpacing(0);
    directionWrapperLayout->addSpacing(30);  // 顶部间距，向下移动标签以对齐
    directionWrapperLayout->addWidget(m_directionLabel);
    directionWrapperLayout->addStretch();  // 添加底部弹性空间
    // 添加到主布局，使用顶部对齐
    mainHorizontalLayout->addLayout(directionWrapperLayout, 0);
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
        for (int i = 0; i < 44; ++i) {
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
    
    // U型布局的数据流动：入口(43) → 42→41→...→22 → 21→20→...→1 → 出口(0)
    // 入口在下排最左边（位置43），出口在上排最左边（位置0）
    // 将所有数据向前移动一格（从位置43向位置0移动）
    moveDataForward();
    
    // 在入口位置（位置43，下排最左边）添加新数据
    m_positionData[43] = PositionData(modelType, quantity, color, "正常");  // 默认状态为正常
    updateLabelDisplay(m_positionLabels[43], modelType, quantity, color, "正常");
    
    qCInfo(logED2) << QString("数据已添加到ED2线入口位置");
    
    // 输出调试信息
    qCInfo(logED2) << "当前所有位置状态:";
    for (int i = 0; i < 44; ++i) {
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
        m_positionLabels[0]->setStyleSheet("QLabel { background-color: #e0e0e0; border: 2px solid #999; border-radius: 5px; font-weight: bold; font-size: 10px; }");
        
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
    
    // 从出口位置（位置0）开始，依次往回查找（向位置43方向）
    int firstNormalPosition = -1;
    int firstAbnormalWithEmptyTrayPosition = -1;  // 第一个选中空托盘+1的异常位置
    
    for (int i = 0; i < 44; ++i) {
        if (!m_positionData[i].isEmpty) {
            // 检查状态：如果是异常
            if (m_positionData[i].status == "异常") {
                // 检查是否选中了空托盘+1
                if (m_positionData[i].addEmptyTray) {
                    // 如果选中了空托盘+1，停止查找，记录这个位置
                    firstAbnormalWithEmptyTrayPosition = i;
                    qCInfo(logED2) << QString("位置%1的车型%2状态为异常且选中空托盘+1，停止查找，准备匹配")
                                   .arg(i).arg(m_positionData[i].modelType);
                    break;
                } else {
                    // 如果没选中空托盘+1，跳过继续查找
                    qCInfo(logED2) << QString("位置%1的车型%2状态为异常但未选中空托盘+1，跳过").arg(i).arg(m_positionData[i].modelType);
                    continue;
                }
            }
            
            // 找到第一个正常状态的车型位置（无论是否匹配）
            firstNormalPosition = i;
            qCInfo(logED2) << QString("找到第一个正常状态的车型 - 位置:%1, 车型:%2, 数量:%3")
                           .arg(i).arg(m_positionData[i].modelType).arg(m_positionData[i].quantity);
            break;
        }
    }
    
    // 如果找到了选中空托盘+1的异常位置，优先处理
    if (firstAbnormalWithEmptyTrayPosition != -1) {
        // 检查该异常车型是否匹配
        bool isMatched = (m_positionData[firstAbnormalWithEmptyTrayPosition].modelType == modelName);
        
        if (!isMatched) {
            // 不匹配，返回false，让MainWindow记录"出口车型不匹配"
            qCWarning(logED2) << QString("选中空托盘+1的异常车型不匹配 - 位置:%1, 实际车型:%2, 目标车型:%3")
                              .arg(firstAbnormalWithEmptyTrayPosition)
                              .arg(m_positionData[firstAbnormalWithEmptyTrayPosition].modelType)
                              .arg(modelName);
            return false;
        }
        
        // 匹配成功，出掉当前异常车型和前面的所有异常车型
        // 先出掉匹配位置之前的所有异常车型（从位置0到firstAbnormalWithEmptyTrayPosition-1）
        for (int i = 0; i < firstAbnormalWithEmptyTrayPosition; ++i) {
            if (!m_positionData[i].isEmpty && m_positionData[i].status == "异常") {
                QString modelType = m_positionData[i].modelType;
                QString quantity = QString::number(m_positionData[i].quantity);
                
                qCInfo(logED2) << QString("先出掉异常车型 - 位置:%1, 车型:%2, 数量:%3")
                               .arg(i).arg(modelType).arg(quantity);
                
                // 清空当前位置的数据（不向前移动）
                m_positionData[i] = PositionData();
                m_positionLabels[i]->setText("");
                m_positionLabels[i]->setStyleSheet("QLabel { background-color: #e0e0e0; border: 2px solid #999; border-radius: 5px; font-weight: bold; font-size: 8px; }");
                
                // 发出数据退出信号（异常车型，传递"异常"状态）
                emit dataExitedWithStatus(modelType, quantity, "异常");
            }
        }
        
        // 然后出掉匹配的异常车型（选中空托盘+1的）
        QString modelType = m_positionData[firstAbnormalWithEmptyTrayPosition].modelType;
        QString quantity = QString::number(m_positionData[firstAbnormalWithEmptyTrayPosition].quantity);
        
        qCInfo(logED2) << QString("出掉匹配的异常车型（选中空托盘+1） - 位置:%1, 车型:%2, 数量:%3")
                       .arg(firstAbnormalWithEmptyTrayPosition).arg(modelType).arg(quantity);
        
        // 清空匹配位置的数据（不向前移动）
        m_positionData[firstAbnormalWithEmptyTrayPosition] = PositionData();
        m_positionLabels[firstAbnormalWithEmptyTrayPosition]->setText("");
        m_positionLabels[firstAbnormalWithEmptyTrayPosition]->setStyleSheet("QLabel { background-color: #e0e0e0; border: 2px solid #999; border-radius: 5px; font-weight: bold; font-size: 8px; }");
        
        qCInfo(logED2) << QString("位置%1的数据已移除，不向前移动").arg(firstAbnormalWithEmptyTrayPosition);
        
        // 发出数据退出信号（匹配的异常车型，传递"异常"状态）
        // 注意：MainWindow需要根据addEmptyTray标志来更新库区的空托盘+1
        emit dataExitedWithStatus(modelType, quantity, "异常");
        
        return true;
    }
    
    // 如果没有找到选中空托盘+1的异常位置，继续原来的逻辑（查找正常车型）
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
            m_positionLabels[i]->setStyleSheet("QLabel { background-color: #e0e0e0; border: 2px solid #999; border-radius: 5px; font-weight: bold; font-size: 8px; }");
            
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
    m_positionLabels[firstNormalPosition]->setStyleSheet("QLabel { background-color: #e0e0e0; border: 2px solid #999; border-radius: 5px; font-weight: bold; font-size: 8px; }");
    
    qCInfo(logED2) << QString("位置%1的数据已移除，不向前移动").arg(firstNormalPosition);
    
    // 发出数据退出信号（匹配的正常车型，传递"取出"状态）
    emit dataExitedWithStatus(modelType, quantity, "取出");
    
    return true;
}

void ED2LineWidget::clearAllData()
{
    for (int i = 0; i < 44; ++i) {
        m_positionData[i].isEmpty = true;
        m_positionLabels[i]->setText("");
        m_positionLabels[i]->setStyleSheet("QLabel { background-color: #e0e0e0; border: 2px solid #999; border-radius: 5px; font-weight: bold; font-size: 8px; }");
    }
}

QList<::PositionData> ED2LineWidget::getPositionData() const
{
    QList<::PositionData> data;
    for (int i = 0; i < 44; ++i) {
        ::PositionData posData;
        posData.position = i;
        posData.modelType = m_positionData[i].modelType;
        posData.quantity = m_positionData[i].quantity;
        posData.color = m_positionData[i].color;
        posData.isEmpty = m_positionData[i].isEmpty;
        // 使用实际的状态，如果为空则默认为"正常"
        posData.status = m_positionData[i].status.isEmpty() ? "正常" : m_positionData[i].status;
        // 包含addEmptyTray标志
        posData.addEmptyTray = m_positionData[i].addEmptyTray;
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
        if (!posData.isEmpty && posData.position >= 0 && posData.position < 44) {
            QString status = posData.status.isEmpty() ? "正常" : posData.status;
            // 使用包含status的构造函数
            m_positionData[posData.position] = PositionData(posData.modelType, posData.quantity, posData.color, status);
            // 设置addEmptyTray标志（只有状态为异常时才能设置为true）
            m_positionData[posData.position].addEmptyTray = (status == "异常") ? posData.addEmptyTray : false;
            updateLabelDisplay(m_positionLabels[posData.position], posData.modelType, posData.quantity, posData.color, status);
        }
    }
}

// 更新指定位置的数据
void ED2LineWidget::updatePositionData(int position, const QString &modelType, int quantity, const QString &color, const QString &status, bool addEmptyTray)
{
    if (position >= 0 && position < 44) {
        QString actualStatus = status.isEmpty() ? "正常" : status;
        // 使用包含status的构造函数
        m_positionData[position] = PositionData(modelType, quantity, color, actualStatus);
        m_positionData[position].isEmpty = false;
        // 设置addEmptyTray标志（只有状态为异常时才能设置为true）
        m_positionData[position].addEmptyTray = (actualStatus == "异常") ? addEmptyTray : false;
        updateLabelDisplay(m_positionLabels[position], modelType, quantity, color, actualStatus);
        qCInfo(logED2) << QString("位置%1数据已更新 - 车型:%2, 数量:%3, 状态:%4, 空托盘+1:%5")
                       .arg(position).arg(modelType).arg(quantity).arg(actualStatus).arg(addEmptyTray ? "是" : "否");
    }
}

// 清空指定位置的数据
void ED2LineWidget::clearPositionData(int position)
{
    if (position >= 0 && position < 44) {
        m_positionData[position] = PositionData();  // 使用默认构造函数清空
        m_positionLabels[position]->setText("");
        m_positionLabels[position]->setStyleSheet("QLabel { background-color: #e0e0e0; border: 2px solid #999; border-radius: 5px; font-weight: bold; font-size: 8px; }");
        qCInfo(logED2) << QString("位置%1数据已清空").arg(position);
    }
}

void ED2LineWidget::moveDataRight()
{
    // 从右到左移动数据（从出口向入口方向）
    for (int i = 43; i > 0; --i) {
        m_positionData[i] = m_positionData[i - 1];  // 移动数据（包括status字段）
        if (!m_positionData[i].isEmpty) {
            // 使用实际的状态，而不是硬编码
            QString status = m_positionData[i].status.isEmpty() ? "正常" : m_positionData[i].status;
            updateLabelDisplay(m_positionLabels[i], m_positionData[i].modelType, m_positionData[i].quantity, m_positionData[i].color, status);
        } else {
            m_positionLabels[i]->setText("");
            m_positionLabels[i]->setStyleSheet("QLabel { background-color: #e0e0e0; border: 2px solid #999; border-radius: 5px; font-weight: bold; font-size: 8px; }");
        }
    }
    
    // 清空最左边的位置
    m_positionData[0] = PositionData();  // 使用默认构造函数清空所有字段（包括status）
    m_positionLabels[0]->setText("");
    m_positionLabels[0]->setStyleSheet("QLabel { background-color: #e0e0e0; border: 2px solid #999; border-radius: 5px; font-weight: bold; font-size: 8px; }");
}

void ED2LineWidget::moveDataForward()
{
    // U型布局的数据流动：入口(43) → 42→41→...→22 → 21→20→...→1 → 出口(0)
    // 入口在下排最左边（位置43），出口在上排最左边（位置0）
    // 数据从入口向出口移动：43→42→41→...→22→21→20→...→1→0
    
    // 从出口位置（位置0）开始，向前移动数据（从位置1到位置43）
    for (int i = 0; i < 43; ++i) {
        m_positionData[i] = m_positionData[i + 1];  // 移动数据（包括status字段）
        if (!m_positionData[i].isEmpty) {
            // 使用实际的状态，而不是硬编码
            QString status = m_positionData[i].status.isEmpty() ? "正常" : m_positionData[i].status;
            updateLabelDisplay(m_positionLabels[i], m_positionData[i].modelType, m_positionData[i].quantity, m_positionData[i].color, status);
        } else {
            m_positionLabels[i]->setText("");
            m_positionLabels[i]->setStyleSheet("QLabel { background-color: #e0e0e0; border: 2px solid #999; border-radius: 5px; font-weight: bold; font-size: 8px; }");
        }
    }
    
    // 清空入口位置（位置43），为新数据做准备
    m_positionData[43] = PositionData();  // 使用默认构造函数清空所有字段（包括status）
    m_positionLabels[43]->setText("");
    m_positionLabels[43]->setStyleSheet("QLabel { background-color: #e0e0e0; border: 2px solid #999; border-radius: 5px; font-weight: bold; font-size: 8px; }");
}

void ED2LineWidget::updateLabelDisplay(QLabel *label, const QString &modelType, int quantity, const QString &color, const QString &status)
{
    QString displayText = getDisplayText(modelType, quantity, status);
    label->setText(displayText);
    
    // 统一使用浅绿色背景，黑色字体（异常状态除外）
    QString bgColor = "#D0FFD0";  // 浅绿色
    QString textColor = "#000000";  // 黑色
    
    // 如果状态为异常，使用红色背景，白色字体
    if (status == "异常") {
        bgColor = "#ff6b6b";  // 红色
        textColor = "white";  // 白色
    }
    
    QString styleSheet = QString("QLabel { background-color: %1; border: 2px solid #333; border-radius: 5px; font-weight: bold; color: %2; font-size: 14px; }")
                        .arg(bgColor).arg(textColor);
    label->setStyleSheet(styleSheet);
}

QString ED2LineWidget::getDisplayText(const QString &modelType, int quantity, const QString &status) const
{
    // 分离数字和中文：将车型名称中的数字显示在第一行，中文显示在第二行
    QString formattedModelType = formatModelType(modelType);
    
    // 如果状态为异常，在车型名称下方显示"异常"
    if (status == "异常") {
        return QString("%1\n异常").arg(formattedModelType);
    }
    return formattedModelType;
}

QString ED2LineWidget::formatModelType(const QString &modelType) const
{
    // 分离数字和中文部分
    // 例如："443前悬" -> "443\n前悬"
    
    if (modelType.isEmpty()) {
        return modelType;
    }
    
    // 查找第一个非数字字符的位置
    int firstNonDigitIndex = -1;
    for (int i = 0; i < modelType.length(); ++i) {
        QChar ch = modelType.at(i);
        if (!ch.isDigit()) {
            firstNonDigitIndex = i;
            break;
        }
    }
    
    // 如果没有找到非数字字符，说明全部是数字，直接返回
    if (firstNonDigitIndex == -1) {
        return modelType;
    }
    
    // 如果第一个字符就是非数字，说明没有数字部分，直接返回
    if (firstNonDigitIndex == 0) {
        return modelType;
    }
    
    // 分离数字和中文部分
    QString numberPart = modelType.left(firstNonDigitIndex);
    QString textPart = modelType.mid(firstNonDigitIndex);
    
    // 如果中文部分为空，只返回数字
    if (textPart.isEmpty()) {
        return numberPart;
    }
    
    // 返回：数字\n中文
    return QString("%1\n%2").arg(numberPart).arg(textPart);
}

void ED2LineWidget::updateLineLabels(const QString &lineName)
{
    // 入口和出口标签使用图片，不再显示文字
    // 如果图片未加载，尝试重新加载
    if (m_entryLabel->pixmap().isNull()) {
        QPixmap entryPixmap(":/img/bluein.png");
        if (!entryPixmap.isNull()) {
            m_entryLabel->setPixmap(entryPixmap.scaled(50, 80, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        }
    }
    
    if (m_exitLabel->pixmap().isNull()) {
        QPixmap exitPixmap(":/img/biluout.png");
        if (!exitPixmap.isNull()) {
            m_exitLabel->setPixmap(exitPixmap.scaled(50, 80, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        }
    }
    
    qCInfo(logED2) << QString("生产线标签已更新 - 使用图片显示");
}

void ED2LineWidget::mouseDoubleClickEvent(QMouseEvent *event)
{
    // 查找被双击的标签
    for (int i = 0; i < 44; ++i) {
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
