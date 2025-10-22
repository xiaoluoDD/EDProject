#ifndef ED2LINEWIDGET_H
#define ED2LINEWIDGET_H

#include <QWidget>
#include <QLabel>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QString>
#include "database.h"

class ED2LineWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ED2LineWidget(QWidget *parent = nullptr);
    
    // 添加新数据到入口（最右边）
    void addDataAtEntry(const QString &modelType, int quantity, const QString &color = "#4ECDC4");
    
    // 移除出口数据（最左边）
    bool removeDataAtExit();
    
    // 清空所有数据
    void clearAllData();
    
    // 获取位置数据
    QList<::PositionData> getPositionData() const;
    
    // 设置位置数据
    void setPositionData(const QList<::PositionData> &data);
    
    // 更新生产线标签
    void updateLineLabels(const QString &currentLine, const QString &ed2Name, const QString &ed3Name);

signals:
    void dataExited(const QString &modelType, const QString &trayType);

private:
    void setupUI();
    void moveDataLeft();
    void moveDataRight();
    void moveDataForward();  // U型布局的数据移动方法
    void updateLabelDisplay(QLabel *label, const QString &modelType, int quantity, const QString &color = "#4ECDC4");
    QString getDisplayText(const QString &modelType, int quantity) const;
    
    // UI组件
    QHBoxLayout *m_mainLayout;
    QLabel *m_exitLabel;        // 出口标签
    QLabel *m_positionLabels[30]; // 30个位置标签
    QLabel *m_entryLabel;       // 入口标签
    
    // 数据结构
    struct PositionData {
        QString modelType;
        int quantity;
        QString color;
        bool isEmpty;
        
        PositionData() : quantity(0), isEmpty(true) {}
        PositionData(const QString &model, int qty, const QString &col = "#4ECDC4") 
            : modelType(model), quantity(qty), color(col), isEmpty(false) {}
    };
    
    PositionData m_positionData[30];
};

#endif // ED2LINEWIDGET_H
