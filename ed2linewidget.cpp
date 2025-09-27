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
    setFixedHeight(300);
    setStyleSheet("QWidget { background-color: #f0f0f0; border: 2px solid #333; border-radius: 5px; }");
    
    // 创建主布局
    m_mainLayout = new QHBoxLayout(this);
    m_mainLayout->setSpacing(8);
    m_mainLayout->setContentsMargins(15, 15, 15, 15);
    
    // 创建出口标签（最左边）
    m_exitLabel = new QLabel("ED2\n出口", this);
    m_exitLabel->setFixedSize(150, 200);
    m_exitLabel->setStyleSheet("QLabel { background-color: #ff6b6b; color: white; border: 2px solid #333; border-radius: 5px; font-weight: bold; font-size: 18px; }");
    m_exitLabel->setAlignment(Qt::AlignCenter);
    m_mainLayout->addWidget(m_exitLabel);
    
    // 创建10个位置标签（从左到右：位置0-9）
    for (int i = 0; i < 10; ++i) {
        m_positionLabels[i] = new QLabel("", this);
        m_positionLabels[i]->setFixedSize(120, 200);
        m_positionLabels[i]->setStyleSheet("QLabel { background-color: #e0e0e0; border: 2px solid #999; border-radius: 5px; font-weight: bold; font-size: 16px; }");
        m_positionLabels[i]->setAlignment(Qt::AlignCenter);
        m_positionLabels[i]->setWordWrap(true);
        m_mainLayout->addWidget(m_positionLabels[i]);
    }
    
    // 创建入口标签（最右边）
    m_entryLabel = new QLabel("ED2\n入口", this);
    m_entryLabel->setFixedSize(150, 200);
    m_entryLabel->setStyleSheet("QLabel { background-color: #4ecdc4; color: white; border: 2px solid #333; border-radius: 5px; font-weight: bold; font-size: 18px; }");
    m_entryLabel->setAlignment(Qt::AlignCenter);
    m_mainLayout->addWidget(m_entryLabel);
    
    // 添加弹性空间
    m_mainLayout->addStretch();
}

void ED2LineWidget::addDataAtEntry(const QString &modelType, int quantity, const QString &color)
{
    qCInfo(logED2) << QString("ED2线入口添加数据 - 车型:%1, 数量:%2, 颜色:%3").arg(modelType).arg(quantity).arg(color);
    
    // 检查是否所有位置都已满
    bool allFull = true;
    for (int i = 0; i < 10; ++i) {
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
    
    // 将所有数据向左移动一格
    moveDataLeft();
    
    // 在最右边（入口）添加新数据
    m_positionData[9] = PositionData(modelType, quantity, color);
    updateLabelDisplay(m_positionLabels[9], modelType, quantity, color);
    
    qCInfo(logED2) << QString("数据已添加到ED2线入口位置");
    
    // 输出调试信息
    qCInfo(logED2) << "当前所有位置状态:";
    for (int i = 0; i < 10; ++i) {
        if (!m_positionData[i].isEmpty) {
            qCInfo(logED2) << QString("位置%1: %2, 数量:%3").arg(i).arg(m_positionData[i].modelType).arg(m_positionData[i].quantity);
        } else {
            qCInfo(logED2) << QString("位置%1: 空").arg(i);
        }
    }
}

bool ED2LineWidget::removeDataAtExit()
{
    if (!m_positionData[0].isEmpty) {
        // 先保存要发出的数据
        QString modelType = m_positionData[0].modelType;
        QString quantity = QString::number(m_positionData[0].quantity);
        
        qCInfo(logED2) << QString("ED2线出口数据移除 - 车型:%1, 数量:%2")
                       .arg(modelType).arg(quantity);
        
        // 先清空最左边的数据
        m_positionData[0] = PositionData(); // 使用默认构造函数清空所有字段
        m_positionLabels[0]->setText("");
        m_positionLabels[0]->setStyleSheet("QLabel { background-color: #e0e0e0; border: 2px solid #999; border-radius: 5px; font-weight: bold; font-size: 12px; }");
        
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
    for (int i = 0; i < 10; ++i) {
        m_positionData[i].isEmpty = true;
        m_positionLabels[i]->setText("");
        m_positionLabels[i]->setStyleSheet("QLabel { background-color: #e0e0e0; border: 2px solid #999; border-radius: 5px; font-weight: bold; font-size: 12px; }");
    }
}

QList<::PositionData> ED2LineWidget::getPositionData() const
{
    QList<::PositionData> data;
    for (int i = 0; i < 10; ++i) {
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
        if (!posData.isEmpty && posData.position >= 0 && posData.position < 10) {
            m_positionData[posData.position] = PositionData(posData.modelType, posData.quantity, posData.color);
            updateLabelDisplay(m_positionLabels[posData.position], posData.modelType, posData.quantity, posData.color);
        }
    }
}

void ED2LineWidget::moveDataRight()
{
    // 从右到左移动数据（从出口向入口方向）
    for (int i = 9; i > 0; --i) {
        m_positionData[i] = m_positionData[i - 1];
        if (!m_positionData[i].isEmpty) {
            updateLabelDisplay(m_positionLabels[i], m_positionData[i].modelType, m_positionData[i].quantity, m_positionData[i].color);
        } else {
            m_positionLabels[i]->setText("");
            m_positionLabels[i]->setStyleSheet("QLabel { background-color: #e0e0e0; border: 2px solid #999; border-radius: 5px; font-weight: bold; font-size: 12px; }");
        }
    }
    
    // 清空最左边的位置
    m_positionData[0].isEmpty = true;
    m_positionLabels[0]->setText("");
    m_positionLabels[0]->setStyleSheet("QLabel { background-color: #e0e0e0; border: 2px solid #999; border-radius: 5px; font-weight: bold; font-size: 12px; }");
}

void ED2LineWidget::moveDataLeft()
{
    // 从右到左移动数据
    for (int i = 0; i < 9; ++i) {
        m_positionData[i] = m_positionData[i + 1];
        if (!m_positionData[i].isEmpty) {
            updateLabelDisplay(m_positionLabels[i], m_positionData[i].modelType, m_positionData[i].quantity, m_positionData[i].color);
        } else {
            m_positionLabels[i]->setText("");
            m_positionLabels[i]->setStyleSheet("QLabel { background-color: #e0e0e0; border: 2px solid #999; border-radius: 5px; font-weight: bold; font-size: 12px; }");
        }
    }
    
    // 清空最右边的位置
    m_positionData[9].isEmpty = true;
    m_positionLabels[9]->setText("");
    m_positionLabels[9]->setStyleSheet("QLabel { background-color: #e0e0e0; border: 2px solid #999; border-radius: 5px; font-weight: bold; font-size: 12px; }");
}

void ED2LineWidget::updateLabelDisplay(QLabel *label, const QString &modelType, int quantity, const QString &color)
{
    QString displayText = getDisplayText(modelType, quantity);
    label->setText(displayText);
    
    // 使用车型绑定的颜色
    QColor bgColor(color);
    QString textColor = bgColor.lightness() > 128 ? "#333" : "white";
    QString styleSheet = QString("QLabel { background-color: %1; border: 2px solid #333; border-radius: 5px; font-weight: bold; color: %2; font-size: 16px; }")
                        .arg(color).arg(textColor);
    label->setStyleSheet(styleSheet);
}

QString ED2LineWidget::getDisplayText(const QString &modelType, int quantity) const
{
    return QString("%1\n数量:%2").arg(modelType).arg(quantity);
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
