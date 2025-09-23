#ifndef ED2LINEWIDGET_H
#define ED2LINEWIDGET_H

#include <QWidget>
#include <QLabel>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QString>

class ED2LineWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ED2LineWidget(QWidget *parent = nullptr);
    
    // 添加新数据到入口（最右边）
    void addDataAtEntry(const QString &modelType, const QString &trayType);
    
    // 移除出口数据（最左边）
    void removeDataAtExit();
    
    // 清空所有数据
    void clearAllData();
    
    // 更新生产线标签
    void updateLineLabels(const QString &currentLine, const QString &ed2Name, const QString &ed3Name);

signals:
    void dataExited(const QString &modelType, const QString &trayType);

private:
    void setupUI();
    void moveDataLeft();
    void updateLabelDisplay(QLabel *label, const QString &modelType, const QString &trayType);
    QString getDisplayText(const QString &modelType, const QString &trayType) const;
    
    // UI组件
    QHBoxLayout *m_mainLayout;
    QLabel *m_exitLabel;        // 出口标签
    QLabel *m_positionLabels[10]; // 10个位置标签
    QLabel *m_entryLabel;       // 入口标签
    
    // 数据结构
    struct PositionData {
        QString modelType;
        QString trayType;
        bool isEmpty;
        
        PositionData() : isEmpty(true) {}
        PositionData(const QString &model, const QString &tray) 
            : modelType(model), trayType(tray), isEmpty(false) {}
    };
    
    PositionData m_positionData[10];
};

#endif // ED2LINEWIDGET_H
