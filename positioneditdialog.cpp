#include "positioneditdialog.h"
#include <QMessageBox>

PositionEditDialog::PositionEditDialog(QWidget *parent)
    : QDialog(parent)
{
    setupUI();
}

void PositionEditDialog::setupUI()
{
    setWindowTitle("编辑位置信息");
    setModal(true);
    setFixedSize(350, 200);
    
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    
    // 车型名称选择
    QHBoxLayout *modelLayout = new QHBoxLayout();
    QLabel *modelLabel = new QLabel("车型名称:", this);
    m_modelComboBox = new QComboBox(this);
    m_modelComboBox->setEditable(false);
    modelLayout->addWidget(modelLabel);
    modelLayout->addWidget(m_modelComboBox);
    mainLayout->addLayout(modelLayout);
    
    // 状态选择
    QHBoxLayout *statusLayout = new QHBoxLayout();
    QLabel *statusLabel = new QLabel("状态:", this);
    m_statusComboBox = new QComboBox(this);
    m_statusComboBox->addItem("正常");
    m_statusComboBox->addItem("异常");
    statusLayout->addWidget(statusLabel);
    statusLayout->addWidget(m_statusComboBox);
    mainLayout->addLayout(statusLayout);
    
    // 是否空托盘+1（只有状态为异常时才能设置）
    QHBoxLayout *addEmptyTrayLayout = new QHBoxLayout();
    m_addEmptyTrayCheckBox = new QCheckBox("是否空托盘+1", this);
    m_addEmptyTrayCheckBox->setChecked(false);  // 默认为否
    m_addEmptyTrayCheckBox->setEnabled(false);  // 默认禁用，只有状态为异常时才能启用
    addEmptyTrayLayout->addWidget(m_addEmptyTrayCheckBox);
    addEmptyTrayLayout->addStretch();
    mainLayout->addLayout(addEmptyTrayLayout);
    
    // 连接状态变化信号，更新是否空托盘+1的可用性
    connect(m_statusComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged), 
            this, &PositionEditDialog::updateAddEmptyTrayEnabled);
    
    // 按钮
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    m_clearButton = new QPushButton("清空", this);
    m_clearButton->setStyleSheet("QPushButton { background-color: #ff6b6b; color: white; font-weight: bold; }");
    buttonLayout->addWidget(m_clearButton);
    buttonLayout->addStretch();
    m_okButton = new QPushButton("确定", this);
    m_cancelButton = new QPushButton("取消", this);
    buttonLayout->addWidget(m_okButton);
    buttonLayout->addWidget(m_cancelButton);
    mainLayout->addLayout(buttonLayout);
    
    // 连接信号
    connect(m_okButton, &QPushButton::clicked, this, &QDialog::accept);
    connect(m_cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_clearButton, &QPushButton::clicked, this, [this]() {
        // 清空按钮点击时，设置标记并接受对话框
        setProperty("clearSelected", true);
        accept();
    });
}

void PositionEditDialog::setModelNames(const QStringList &modelNames)
{
    m_modelComboBox->clear();
    m_modelComboBox->addItems(modelNames);
}

void PositionEditDialog::setCurrentModelName(const QString &modelName)
{
    int index = m_modelComboBox->findText(modelName);
    if (index >= 0) {
        m_modelComboBox->setCurrentIndex(index);
    } else {
        // 如果找不到，添加到列表并选中
        m_modelComboBox->addItem(modelName);
        m_modelComboBox->setCurrentIndex(m_modelComboBox->count() - 1);
    }
}

void PositionEditDialog::setCurrentStatus(const QString &status)
{
    // 临时断开信号，避免触发updateAddEmptyTrayEnabled导致复选框状态被重置
    m_statusComboBox->blockSignals(true);
    int index = m_statusComboBox->findText(status);
    if (index >= 0) {
        m_statusComboBox->setCurrentIndex(index);
    } else {
        // 如果找不到，默认选择"正常"
        m_statusComboBox->setCurrentIndex(0);
    }
    m_statusComboBox->blockSignals(false);
    // 手动调用一次updateAddEmptyTrayEnabled，更新复选框的可用性
    updateAddEmptyTrayEnabled();
}

QString PositionEditDialog::getSelectedModelName() const
{
    return m_modelComboBox->currentText();
}

QString PositionEditDialog::getSelectedStatus() const
{
    return m_statusComboBox->currentText();
}

bool PositionEditDialog::isClearSelected() const
{
    return property("clearSelected").toBool();
}

void PositionEditDialog::setAddEmptyTray(bool addEmptyTray)
{
    // 先更新可用性
    updateAddEmptyTrayEnabled();
    // 设置选中状态（只有在状态为异常时才会生效，因为updateAddEmptyTrayEnabled会处理非异常情况）
    bool isAbnormal = (m_statusComboBox->currentText() == "异常");
    if (isAbnormal) {
        // 状态为异常时，设置用户指定的值
        m_addEmptyTrayCheckBox->setChecked(addEmptyTray);
    }
    // 如果状态不是异常，updateAddEmptyTrayEnabled已经将其设置为false，这里不需要再设置
}

bool PositionEditDialog::getAddEmptyTray() const
{
    return m_addEmptyTrayCheckBox->isChecked();
}

void PositionEditDialog::updateAddEmptyTrayEnabled()
{
    // 只有状态为异常时才能设置为是
    bool isAbnormal = (m_statusComboBox->currentText() == "异常");
    m_addEmptyTrayCheckBox->setEnabled(isAbnormal);
    
    // 如果状态不是异常，自动取消选中
    if (!isAbnormal) {
        m_addEmptyTrayCheckBox->setChecked(false);
    }
}

