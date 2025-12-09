#ifndef ED2LINEWIDGET_H
#define ED2LINEWIDGET_H

#include <QWidget>
#include <QLabel>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QString>
#include <QMouseEvent>
#include <QTimer>
#include "database.h"

class ED2LineWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ED2LineWidget(QWidget *parent = nullptr);
    
    // 添加新数据到入口（最右边）
    void addDataAtEntry(const QString &modelType, int quantity, const QString &color = "#4ECDC4");
    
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
    void updatePositionData(int position, const QString &modelType, int quantity, const QString &color, const QString &status = "正常");
    
    // 清空指定位置的数据
    void clearPositionData(int position);
    
    // 流水灯控制
    void startRunningLight();  // 启动流水灯
    void stopRunningLight();   // 停止流水灯
    void setRunningLightEnabled(bool enabled);  // 设置流水灯启用状态

signals:
    void dataExited(const QString &modelType, const QString &trayType);
    void dataExitedWithStatus(const QString &modelType, const QString &trayType, const QString &status);  // 带状态的退出信号
    void positionDoubleClicked(int position);  // 位置双击信号

protected:
    // 重写鼠标双击事件
    void mouseDoubleClickEvent(QMouseEvent *event) override;

private slots:
    void onRunningLightTimer();  // 流水灯定时器槽函数

private:
    void setupUI();
    void moveDataLeft();
    void moveDataRight();
    void moveDataForward();  // U型布局的数据移动方法
    void updateLabelDisplay(QLabel *label, const QString &modelType, int quantity, const QString &color = "#4ECDC4", const QString &status = "正常");
    QString getDisplayText(const QString &modelType, int quantity, const QString &status = "正常") const;
    void updateRunningLight();  // 更新流水灯高亮位置
    QString getNormalStyleSheet(int position) const;  // 获取正常状态的样式表
    QString getHighlightStyleSheet(int position) const;  // 获取高亮状态的样式表
    void updateLabelStyle(QLabel *label, int position);  // 更新标签样式（考虑流水灯高亮）
    
    // UI组件
    QHBoxLayout *m_mainLayout;
    QLabel *m_exitLabel;        // 出口标签
    QLabel *m_positionLabels[30]; // 30个位置标签
    QLabel *m_entryLabel;       // 入口标签
    
    // 流水灯相关
    QTimer *m_runningLightTimer;  // 流水灯定时器
    int m_currentHighlightPosition;  // 当前高亮位置（-1表示无高亮）
    bool m_runningLightEnabled;  // 流水灯是否启用
    
    // 数据结构
    struct PositionData {
        QString modelType;
        int quantity;
        QString color;
        bool isEmpty;
        QString status;  // 状态：正常/异常
        
        PositionData() : quantity(0), isEmpty(true), status("正常") {}
        PositionData(const QString &model, int qty, const QString &col = "#4ECDC4", const QString &stat = "正常") 
            : modelType(model), quantity(qty), color(col), isEmpty(false), status(stat) {}
    };
    
    PositionData m_positionData[30];
};

#endif // ED2LINEWIDGET_H
