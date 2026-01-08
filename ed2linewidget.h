#ifndef ED2LINEWIDGET_H
#define ED2LINEWIDGET_H

#include <QWidget>
#include <QLabel>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QString>
#include <QMouseEvent>
#include "database.h"

class ED2LineWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ED2LineWidget(QWidget *parent = nullptr);
    
    // 添加新数据到入口（最右边）
    void addDataAtEntry(const QString &modelType, int quantity, const QString &color = "#90EE90");
    
    // 移除出口数据（最左边）- 旧方法，保留兼容性
    bool removeDataAtExit();
    
    // 移除出口数据（带车型匹配）- 从出口依次往回查找匹配的车型
    bool removeDataAtExitWithModelMatch(const QString &modelName);
    
    // 清空所有数据
    void clearAllData();
    
    // 获取位置数据
    QList<::PositionData> getPositionData() const;
    
    // 设置位置数据
    void setPositionData(const QList<::PositionData> &data);
    
    // 更新生产线标签（统一使用固定名称）
    void updateLineLabels(const QString &lineName = "ED生产线");
    
    // 更新指定位置的数据
    void updatePositionData(int position, const QString &modelType, int quantity, const QString &color, const QString &status = "正常", bool addEmptyTray = false);
    
    // 清空指定位置的数据
    void clearPositionData(int position);

signals:
    void dataExited(const QString &modelType, const QString &trayType);
    void dataExitedWithStatus(const QString &modelType, const QString &trayType, const QString &status);  // 带状态的退出信号
    void positionDoubleClicked(int position);  // 位置双击信号

protected:
    // 重写鼠标双击事件
    void mouseDoubleClickEvent(QMouseEvent *event) override;

private:
    void setupUI();
    void moveDataLeft();
    void moveDataRight();
    void moveDataForward();  // U型布局的数据移动方法
    void updateLabelDisplay(QLabel *label, const QString &modelType, int quantity, const QString &color = "#4ECDC4", const QString &status = "正常");
    QString getDisplayText(const QString &modelType, int quantity, const QString &status = "正常") const;
    QString formatModelType(const QString &modelType) const;  // 格式化车型名称：分离数字和中文
    
    // UI组件
    QHBoxLayout *m_mainLayout;
    QLabel *m_exitLabel;        // 出口标签
    QLabel *m_positionLabels[44]; // 44个位置标签
    QLabel *m_entryLabel;       // 入口标签
    QLabel *m_directionLabel;   // 方向标签（最右侧，横跨两行）
    
    // 数据结构
    struct PositionData {
        QString modelType;
        int quantity;
        QString color;
        bool isEmpty;
        QString status;  // 状态：正常/异常
        bool addEmptyTray;  // 是否空托盘+1（只有状态为异常时才能设置为true）
        
        PositionData() : quantity(0), isEmpty(true), status("正常"), addEmptyTray(false) {}
        PositionData(const QString &model, int qty, const QString &col = "#4ECDC4", const QString &stat = "正常") 
            : modelType(model), quantity(qty), color(col), isEmpty(false), status(stat), addEmptyTray(false) {}
    };
    
    PositionData m_positionData[44];
};

#endif // ED2LINEWIDGET_H
