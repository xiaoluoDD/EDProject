#include "ed2linewidget.h"
#include <QFont>
#include <QPalette>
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
    m_exitLabel = new QLabel("ED2\n出口", this);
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
        topRowLayout->addWidget(m_positionLabels[i]);
    }
    
    // 上排右侧空白
    topRowLayout->addStretch();
    
    // 创建入口标签（下排最左边）
    m_entryLabel = new QLabel("ED2\n入口", this);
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
    
    // U型布局的数据流动：入口(0) → 下排(15-29) → 上排(14-0) → 出口(0)
    // 数据流动路径：0→15→16→17→18→19→20→21→22→23→24→25→26→27→28→29→14→13→12→11→10→9→8→7→6→5→4→3→2→1→0
    // 将所有数据向前移动一格
    moveDataForward();
    
    // 在入口位置（位置0）添加新数据
    m_positionData[0] = PositionData(modelType, quantity, color);
    updateLabelDisplay(m_positionLabels[0], modelType, quantity, color);
    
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

void ED2LineWidget::clearAllData()
{
    for (int i = 0; i < 30; ++i) {
        m_positionData[i].isEmpty = true;
        m_positionLabels[i]->setText("");
        m_positionLabels[i]->setStyleSheet("QLabel { background-color: #e0e0e0; border: 2px solid #999; border-radius: 5px; font-weight: bold; font-size: 8px; }");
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
            m_positionData[posData.position] = PositionData(posData.modelType, posData.quantity, posData.color);
            updateLabelDisplay(m_positionLabels[posData.position], posData.modelType, posData.quantity, posData.color);
        }
    }
}

void ED2LineWidget::moveDataRight()
{
    // 从右到左移动数据（从出口向入口方向）
    for (int i = 29; i > 0; --i) {
        m_positionData[i] = m_positionData[i - 1];
        if (!m_positionData[i].isEmpty) {
            updateLabelDisplay(m_positionLabels[i], m_positionData[i].modelType, m_positionData[i].quantity, m_positionData[i].color);
        } else {
            m_positionLabels[i]->setText("");
            m_positionLabels[i]->setStyleSheet("QLabel { background-color: #e0e0e0; border: 2px solid #999; border-radius: 5px; font-weight: bold; font-size: 8px; }");
        }
    }
    
    // 清空最左边的位置
    m_positionData[0].isEmpty = true;
    m_positionLabels[0]->setText("");
    m_positionLabels[0]->setStyleSheet("QLabel { background-color: #e0e0e0; border: 2px solid #999; border-radius: 5px; font-weight: bold; font-size: 8px; }");
}

void ED2LineWidget::moveDataForward()
{
    // U型布局的数据流动：入口(0) → 下排(15-29) → 上排(14-0) → 出口(0)
    // 数据流动路径：0→15→16→17→18→19→20→21→22→23→24→25→26→27→28→29→14→13→12→11→10→9→8→7→6→5→4→3→2→1→0
    // 注意：入口和出口都在位置0，但入口是下排最左边，出口是上排最左边
    
    // 从出口位置开始向前移动数据
    for (int i = 29; i > 0; --i) {
        m_positionData[i] = m_positionData[i - 1];
        if (!m_positionData[i].isEmpty) {
            updateLabelDisplay(m_positionLabels[i], m_positionData[i].modelType, m_positionData[i].quantity, m_positionData[i].color);
        } else {
            m_positionLabels[i]->setText("");
            m_positionLabels[i]->setStyleSheet("QLabel { background-color: #e0e0e0; border: 2px solid #999; border-radius: 5px; font-weight: bold; font-size: 8px; }");
        }
    }
    
    // 清空入口位置（位置0）
    m_positionData[0].isEmpty = true;
    m_positionLabels[0]->setText("");
    m_positionLabels[0]->setStyleSheet("QLabel { background-color: #e0e0e0; border: 2px solid #999; border-radius: 5px; font-weight: bold; font-size: 8px; }");
}

void ED2LineWidget::updateLabelDisplay(QLabel *label, const QString &modelType, int quantity, const QString &color)
{
    QString displayText = getDisplayText(modelType, quantity);
    label->setText(displayText);
    
    // 使用车型绑定的颜色
    QColor bgColor(color);
    QString textColor = bgColor.lightness() > 128 ? "#333" : "white";
    QString styleSheet = QString("QLabel { background-color: %1; border: 2px solid #333; border-radius: 5px; font-weight: bold; color: %2; font-size: 8px; }")
                        .arg(color).arg(textColor);
    label->setStyleSheet(styleSheet);
}

QString ED2LineWidget::getDisplayText(const QString &modelType, int quantity) const
{
    return modelType;  // 只显示车型名称，不显示数量
}

void ED2LineWidget::updateLineLabels(const QString &currentLine, const QString &ed2Name, const QString &ed3Name)
{
    // 更新入口和出口标签
    if (currentLine == "ED2") {
        m_entryLabel->setText(QString("%1\n入口").arg(ed2Name));
        m_exitLabel->setText(QString("%1\n出口").arg(ed2Name));
    } else if (currentLine == "ED3") {
        m_entryLabel->setText(QString("%1\n入口").arg(ed3Name));
        m_exitLabel->setText(QString("%1\n出口").arg(ed3Name));
    }
    
    qCInfo(logED2) << QString("生产线标签已更新 - 当前:%1, ED2:%2, ED3:%3").arg(currentLine).arg(ed2Name).arg(ed3Name);
}
