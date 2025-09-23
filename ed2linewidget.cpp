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
    setFixedHeight(120);
    setStyleSheet("QWidget { background-color: #f0f0f0; border: 2px solid #333; border-radius: 5px; }");
    
    // 创建主布局
    m_mainLayout = new QHBoxLayout(this);
    m_mainLayout->setSpacing(8);
    m_mainLayout->setContentsMargins(15, 15, 15, 15);
    
    // 创建出口标签
    m_exitLabel = new QLabel("ED2\n出口", this);
    m_exitLabel->setFixedSize(100, 80);
    m_exitLabel->setStyleSheet("QLabel { background-color: #ff6b6b; color: white; border: 2px solid #333; border-radius: 5px; font-weight: bold; font-size: 14px; }");
    m_exitLabel->setAlignment(Qt::AlignCenter);
    m_mainLayout->addWidget(m_exitLabel);
    
    // 创建10个位置标签
    for (int i = 0; i < 10; ++i) {
        m_positionLabels[i] = new QLabel("", this);
        m_positionLabels[i]->setFixedSize(80, 80);
        m_positionLabels[i]->setStyleSheet("QLabel { background-color: #e0e0e0; border: 2px solid #999; border-radius: 5px; font-weight: bold; font-size: 12px; }");
        m_positionLabels[i]->setAlignment(Qt::AlignCenter);
        m_positionLabels[i]->setWordWrap(true);
        m_mainLayout->addWidget(m_positionLabels[i]);
    }
    
    // 创建入口标签
    m_entryLabel = new QLabel("ED2\n入口", this);
    m_entryLabel->setFixedSize(100, 80);
    m_entryLabel->setStyleSheet("QLabel { background-color: #4ecdc4; color: white; border: 2px solid #333; border-radius: 5px; font-weight: bold; font-size: 14px; }");
    m_entryLabel->setAlignment(Qt::AlignCenter);
    m_mainLayout->addWidget(m_entryLabel);
    
    // 添加弹性空间
    m_mainLayout->addStretch();
}

void ED2LineWidget::addDataAtEntry(const QString &modelType, const QString &trayType)
{
    qCInfo(logED2) << QString("ED2线入口添加数据 - 车型:%1, 托盘类型:%2").arg(modelType).arg(trayType);
    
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
    m_positionData[9] = PositionData(modelType, trayType);
    updateLabelDisplay(m_positionLabels[9], modelType, trayType);
    
    qCInfo(logED2) << QString("数据已添加到ED2线入口位置");
}

void ED2LineWidget::removeDataAtExit()
{
    if (!m_positionData[0].isEmpty) {
        qCInfo(logED2) << QString("ED2线出口数据移除 - 车型:%1, 托盘类型:%2")
                       .arg(m_positionData[0].modelType).arg(m_positionData[0].trayType);
        
        // 发出数据退出信号
        emit dataExited(m_positionData[0].modelType, m_positionData[0].trayType);
        
        // 清空最左边的数据
        m_positionData[0].isEmpty = true;
        m_positionLabels[0]->setText("");
        m_positionLabels[0]->setStyleSheet("QLabel { background-color: #e0e0e0; border: 2px solid #999; border-radius: 5px; font-weight: bold; font-size: 12px; }");
        
        qCInfo(logED2) << "ED2线出口数据已移除";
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

void ED2LineWidget::moveDataLeft()
{
    // 从右到左移动数据
    for (int i = 0; i < 9; ++i) {
        m_positionData[i] = m_positionData[i + 1];
        if (!m_positionData[i].isEmpty) {
            updateLabelDisplay(m_positionLabels[i], m_positionData[i].modelType, m_positionData[i].trayType);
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

void ED2LineWidget::updateLabelDisplay(QLabel *label, const QString &modelType, const QString &trayType)
{
    QString displayText = getDisplayText(modelType, trayType);
    label->setText(displayText);
    
    // 根据托盘类型设置不同的颜色
    if (trayType == "满托盘") {
        label->setStyleSheet("QLabel { background-color: #ffd93d; border: 2px solid #333; border-radius: 5px; font-weight: bold; color: #333; font-size: 12px; }");
    } else if (trayType == "空托盘") {
        label->setStyleSheet("QLabel { background-color: #6c5ce7; border: 2px solid #333; border-radius: 5px; font-weight: bold; color: white; font-size: 12px; }");
    }
}

QString ED2LineWidget::getDisplayText(const QString &modelType, const QString &trayType) const
{
    return QString("%1\n%2").arg(modelType).arg(trayType);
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
