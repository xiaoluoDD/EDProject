#ifndef POSITIONEDITDIALOG_H
#define POSITIONEDITDIALOG_H

#include <QDialog>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QCheckBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QStringList>

class PositionEditDialog : public QDialog
{
    Q_OBJECT

public:
    explicit PositionEditDialog(QWidget *parent = nullptr);
    
    // 设置当前车型名称列表（从车型管理获取）
    void setModelNames(const QStringList &modelNames);
    
    // 设置当前选中的车型名称
    void setCurrentModelName(const QString &modelName);
    
    // 设置当前状态
    void setCurrentStatus(const QString &status);
    
    // 设置是否空托盘+1
    void setAddEmptyTray(bool addEmptyTray);
    
    // 获取选中的车型名称
    QString getSelectedModelName() const;
    
    // 获取选中的状态
    QString getSelectedStatus() const;
    
    // 获取是否空托盘+1
    bool getAddEmptyTray() const;
    
    // 是否选择了清空
    bool isClearSelected() const;

private:
    QComboBox *m_modelComboBox;
    QComboBox *m_statusComboBox;
    QCheckBox *m_addEmptyTrayCheckBox;  // 是否空托盘+1复选框
    QPushButton *m_okButton;
    QPushButton *m_cancelButton;
    QPushButton *m_clearButton;  // 清空按钮
    
    void setupUI();
    void updateAddEmptyTrayEnabled();  // 根据状态更新是否空托盘+1的可用性
};

#endif // POSITIONEDITDIALOG_H

