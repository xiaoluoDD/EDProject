#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "logger.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_dataModel(new DataModel(this))
    , m_modelManager(new ModelManager(this))
    , m_tcpClient(new TcpClient(this))
    , m_currentLine("ED2")
    , m_ed2Name("ED2生产线")
    , m_ed3Name("ED3生产线")
    , m_totalRecords(0)
{
    qCInfo(logUI) << "MainWindow构造函数开始";
    
    ui->setupUi(this);
    setupUI();
    setupConnections();
    setupTable();
    updateStatus();
    
    qCInfo(logUI) << "MainWindow初始化完成";
}

MainWindow::~MainWindow()
{
    qCInfo(logUI) << "MainWindow析构函数开始";
    delete ui;
    qCInfo(logUI) << "MainWindow析构完成";
}

void MainWindow::setupUI()
{
    // 设置窗口属性
    setWindowTitle("电泳部品数据记录软件 v1.0");
    
    // 设置表格列宽
    ui->tableWidget_data->setColumnWidth(0, 150); // 记录时间
    ui->tableWidget_data->setColumnWidth(1, 80);   // 生产线
    ui->tableWidget_data->setColumnWidth(2, 60);   // 位置
    ui->tableWidget_data->setColumnWidth(3, 80);   // 托盘类型
    ui->tableWidget_data->setColumnWidth(4, 100);  // 车型
    ui->tableWidget_data->setColumnWidth(5, 80);   // 操作
    
    // 设置状态栏
    statusBar()->showMessage("就绪");
}

void MainWindow::setupConnections()
{
    // 按钮连接
    connect(ui->pushButton_add, &QPushButton::clicked, this, &MainWindow::onAddRecord);
    connect(ui->pushButton_clear, &QPushButton::clicked, this, &MainWindow::onClearTable);
    
    // 菜单连接
    connect(ui->action_export, &QAction::triggered, this, &MainWindow::onExportData);
    connect(ui->action_exit, &QAction::triggered, this, &MainWindow::onExit);
    
    // 数据模型连接
    connect(m_dataModel, &DataModel::recordAdded, this, &MainWindow::onRecordAdded);
    connect(m_dataModel, &DataModel::recordsCleared, this, &MainWindow::onRecordsCleared);
    connect(m_dataModel, &DataModel::recordCountChanged, this, &MainWindow::onRecordCountChanged);
    
    // ED2线可视化连接
    connect(ui->ed2LineWidget, &ED2LineWidget::dataExited, this, &MainWindow::onED2DataExited);
    
    // 车型管理连接
    connect(ui->pushButton_add_model, &QPushButton::clicked, this, &MainWindow::onAddModel);
    connect(ui->pushButton_clear_models, &QPushButton::clicked, this, &MainWindow::onClearModels);
    connect(ui->pushButton_refresh, &QPushButton::clicked, this, &MainWindow::updateModelComboBox);
    connect(m_modelManager, &ModelManager::modelAdded, this, &MainWindow::onModelAdded);
    connect(m_modelManager, &ModelManager::modelRemoved, this, &MainWindow::onModelRemoved);
    connect(m_modelManager, &ModelManager::modelUpdated, this, &MainWindow::onModelUpdated);
    connect(m_modelManager, &ModelManager::modelsCleared, this, &MainWindow::onModelsCleared);
    
    // 回车键添加记录
    connect(ui->comboBox_model, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onAddRecord);
    
    // TCP通讯连接
    connect(ui->pushButton_connect, &QPushButton::clicked, this, &MainWindow::onConnectToServer);
    connect(ui->pushButton_disconnect, &QPushButton::clicked, this, &MainWindow::onDisconnectFromServer);
    connect(ui->pushButton_apply_line, &QPushButton::clicked, this, &MainWindow::onApplyLineConfig);
    connect(m_tcpClient, &TcpClient::connected, this, &MainWindow::onTcpConnected);
    connect(m_tcpClient, &TcpClient::disconnected, this, &MainWindow::onTcpDisconnected);
    connect(m_tcpClient, &TcpClient::dataReceived, this, &MainWindow::onTcpDataReceived);
    connect(m_tcpClient, &TcpClient::errorOccurred, this, &MainWindow::onTcpError);
    connect(m_tcpClient, &TcpClient::heartbeatReceived, this, &MainWindow::onTcpHeartbeatReceived);
}

void MainWindow::setupTable()
{
    // 设置数据记录表格属性
    ui->tableWidget_data->setAlternatingRowColors(true);
    ui->tableWidget_data->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableWidget_data->setSortingEnabled(true);
    
    // 设置数据记录表头
    QStringList headers;
    headers << "记录时间" << "生产线" << "位置" << "托盘类型" << "车型" << "操作";
    ui->tableWidget_data->setHorizontalHeaderLabels(headers);
    
    // 设置车型管理表格属性
    ui->tableWidget_models->setAlternatingRowColors(true);
    ui->tableWidget_models->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableWidget_models->setSortingEnabled(true);
    
    // 设置车型管理表头
    QStringList modelHeaders;
    modelHeaders << "车型代码" << "车型名称" << "数量";
    ui->tableWidget_models->setHorizontalHeaderLabels(modelHeaders);
    
    // 初始化车型下拉框
    updateModelComboBox();
    
    // 加载生产线配置
    loadLineConfig();
    updateLineDisplayNames();
}

void MainWindow::onAddRecord()
{
    qCInfo(logData) << "开始添加记录";
    
    // 获取输入数据
    QString lineName = ui->comboBox_line->currentText();
    QString position = ui->comboBox_position->currentText();
    QString trayType = ui->comboBox_tray_type->currentText();
    QString modelType = ui->comboBox_model->currentText();
    
    qCDebug(logData) << QString("输入数据 - 生产线:%1, 位置:%2, 托盘类型:%3, 车型:%4")
                    .arg(lineName).arg(position).arg(trayType).arg(modelType);
    
    // 验证输入
    if (modelType.isEmpty()) {
        qCWarning(logData) << "车型编号为空，显示警告";
        QMessageBox::warning(this, "警告", "请输入车型编号！");
        ui->comboBox_model->setFocus();
        return;
    }
    
    // 创建记录
    DataModel::TrayRecord record;
    record.recordTime = QDateTime::currentDateTime();
    record.lineName = lineName;
    record.position = position;
    record.trayType = trayType;
    record.modelType = modelType;
    record.operation = getOperationText(position, trayType);
    
    // 添加到数据模型
    m_dataModel->addRecord(record);
    qCInfo(logData) << QString("记录已添加到数据模型 - 车型:%1, 操作:%2").arg(modelType).arg(record.operation);
    
    // 发送数据到服务器
    sendRecordToServer(record);
    
    // 如果是ED2线入口数据，更新可视化界面
    if (lineName == "ED2" && position == "入口") {
        ui->ed2LineWidget->addDataAtEntry(modelType, trayType);
        qCInfo(logED2) << QString("ED2线可视化界面已更新 - 车型:%1, 托盘类型:%2").arg(modelType).arg(trayType);
    }
    
    // 更新状态
    statusBar()->showMessage(QString("已添加记录: %1 - %2").arg(lineName).arg(modelType));
    qCInfo(logData) << "记录添加完成";
}

void MainWindow::onClearTable()
{
    qCInfo(logData) << "用户请求清空表格";
    
    int ret = QMessageBox::question(this, "确认", "确定要清空所有记录吗？", 
                                   QMessageBox::Yes | QMessageBox::No);
    if (ret == QMessageBox::Yes) {
        qCInfo(logData) << "用户确认清空，开始清空数据";
        m_dataModel->clearRecords();
        ui->ed2LineWidget->clearAllData();
        statusBar()->showMessage("已清空所有记录");
        qCInfo(logData) << "数据清空完成";
    } else {
        qCInfo(logData) << "用户取消清空操作";
    }
}

void MainWindow::onExportData()
{
    qCInfo(logData) << "用户请求导出数据";
    
    QString filename = QFileDialog::getSaveFileName(this, "导出数据", 
                                                   "电泳部品数据记录.csv", 
                                                   "CSV文件 (*.csv)");
    if (!filename.isEmpty()) {
        qCInfo(logData) << QString("开始导出数据到文件: %1").arg(filename);
        exportToCSV(filename);
        statusBar()->showMessage(QString("数据已导出到: %1").arg(filename));
        qCInfo(logData) << "数据导出完成";
    } else {
        qCInfo(logData) << "用户取消导出操作";
    }
}

void MainWindow::onExit()
{
    close();
}

void MainWindow::onRecordAdded(const DataModel::TrayRecord &record)
{
    addTableRow(record);
    updateStatus();
}

void MainWindow::onRecordsCleared()
{
    ui->tableWidget_data->setRowCount(0);
    updateStatus();
}

void MainWindow::onRecordCountChanged(int count)
{
    m_totalRecords = count;
    updateStatus();
}

void MainWindow::onED2DataExited(const QString &modelType, const QString &trayType)
{
    qCInfo(logED2) << QString("ED2线数据退出 - 车型:%1, 托盘类型:%2").arg(modelType).arg(trayType);
    
    // 当ED2线数据退出时，可以在这里添加额外的处理逻辑
    // 比如记录退出时间，或者发送到其他系统
    statusBar()->showMessage(QString("ED2线数据退出: %1 - %2").arg(modelType).arg(trayType));
}

void MainWindow::addTableRow(const DataModel::TrayRecord &record)
{
    int row = ui->tableWidget_data->rowCount();
    ui->tableWidget_data->insertRow(row);
    
    // 记录时间
    ui->tableWidget_data->setItem(row, 0, new QTableWidgetItem(record.recordTime.toString("yyyy-MM-dd hh:mm:ss")));
    
    // 生产线
    ui->tableWidget_data->setItem(row, 1, new QTableWidgetItem(record.lineName));
    
    // 位置
    ui->tableWidget_data->setItem(row, 2, new QTableWidgetItem(record.position));
    
    // 托盘类型
    ui->tableWidget_data->setItem(row, 3, new QTableWidgetItem(record.trayType));
    
    // 车型
    ui->tableWidget_data->setItem(row, 4, new QTableWidgetItem(record.modelType));
    
    // 操作
    ui->tableWidget_data->setItem(row, 5, new QTableWidgetItem(record.operation));
}

QString MainWindow::getOperationText(const QString &position, const QString &trayType) const
{
    if (position == "入口") {
        return trayType == "满托盘" ? "满托盘投入" : "空托盘投入";
    } else {
        return trayType == "满托盘" ? "满托盘送出" : "空托盘送出";
    }
}

void MainWindow::exportToCSV(const QString &filename)
{
    QFile file(filename);
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::critical(this, "错误", "无法创建文件！");
        return;
    }
    
    // 写入UTF-8 BOM
    QByteArray bom = QByteArray::fromHex("EFBBBF");
    file.write(bom);
    
    // 准备CSV内容
    QString csvContent;
    csvContent += "记录时间,生产线,位置,托盘类型,车型,操作\n";
    
    // 添加数据
    QList<DataModel::TrayRecord> records = m_dataModel->getAllRecords();
    for (const auto &record : records) {
        csvContent += record.recordTime.toString("yyyy-MM-dd hh:mm:ss") + "," +
                     record.lineName + "," +
                     record.position + "," +
                     record.trayType + "," +
                     record.modelType + "," +
                     record.operation + "\n";
    }
    
    // 写入UTF-8编码的内容
    file.write(csvContent.toUtf8());
    file.close();
    
    qCInfo(logData) << QString("CSV文件已导出: %1").arg(filename);
}

void MainWindow::updateStatus()
{
    ui->label_count->setText(QString("记录总数: %1").arg(m_totalRecords));
    ui->progressBar->setMaximum(qMax(1, m_totalRecords));
    ui->progressBar->setValue(m_totalRecords);
}

void MainWindow::updateModelComboBox()
{
    ui->comboBox_model->clear();
    QStringList codes = m_modelManager->getModelCodes();
    for (const QString &code : codes) {
        QString displayText = m_modelManager->getModelDisplayText(code);
        ui->comboBox_model->addItem(displayText, code);
    }
}

// 车型管理相关方法
void MainWindow::onAddModel()
{
    QString code = ui->lineEdit_model_code->text().trimmed();
    QString name = ui->lineEdit_model_name->text().trimmed();
    int quantity = ui->spinBox_model_quantity->value();
    
    qCInfo(logData) << QString("添加车型请求 - 代码:%1, 名称:%2, 数量:%3").arg(code).arg(name).arg(quantity);
    
    if (code.isEmpty() || name.isEmpty()) {
        qCWarning(logData) << "车型代码或名称为空";
        QMessageBox::warning(this, "警告", "请输入车型代码和名称！");
        ui->lineEdit_model_code->setFocus();
        return;
    }
    
    if (m_modelManager->addModel(code, name, quantity)) {
        ui->lineEdit_model_code->clear();
        ui->lineEdit_model_name->clear();
        ui->spinBox_model_quantity->setValue(1);
        ui->lineEdit_model_code->setFocus();
        qCInfo(logData) << "车型添加成功";
    } else {
        qCWarning(logData) << "车型添加失败";
        QMessageBox::warning(this, "错误", "添加车型失败！可能是车型代码已存在。");
    }
}

void MainWindow::onClearModels()
{
    qCInfo(logData) << "用户请求删除选中车型";
    
    // 获取选中的行
    QList<QTableWidgetItem*> selectedItems = ui->tableWidget_models->selectedItems();
    if (selectedItems.isEmpty()) {
        QMessageBox::information(this, "提示", "请先选择要删除的车型！");
        return;
    }
    
    // 获取选中的车型代码
    QSet<QString> selectedCodes;
    for (QTableWidgetItem* item : selectedItems) {
        if (item->column() == 0) { // 车型代码列
            selectedCodes.insert(item->text());
        }
    }
    
    if (selectedCodes.isEmpty()) {
        QMessageBox::information(this, "提示", "请先选择要删除的车型！");
        return;
    }
    
    QString codesText = selectedCodes.values().join(", ");
    int ret = QMessageBox::question(this, "确认", 
                                   QString("确定要删除选中的车型吗？\n车型代码: %1").arg(codesText), 
                                   QMessageBox::Yes | QMessageBox::No);
    if (ret == QMessageBox::Yes) {
        qCInfo(logData) << "用户确认删除，开始删除车型";
        for (const QString& code : selectedCodes) {
            m_modelManager->removeModel(code);
        }
        qCInfo(logData) << "车型删除完成";
    } else {
        qCInfo(logData) << "用户取消删除操作";
    }
}

void MainWindow::onModelAdded(const ModelManager::ModelInfo &model)
{
    qCInfo(logData) << QString("车型已添加 - 代码:%1, 名称:%2").arg(model.code).arg(model.name);
    updateModelComboBox();
    addModelTableRow(model);
}

void MainWindow::onModelRemoved(const QString &code)
{
    qCInfo(logData) << QString("车型已移除 - 代码:%1").arg(code);
    updateModelComboBox();
    removeModelTableRow(code);
}

void MainWindow::onModelUpdated(const ModelManager::ModelInfo &model)
{
    qCInfo(logData) << QString("车型已更新 - 代码:%1, 名称:%2").arg(model.code).arg(model.name);
    updateModelTableRow(model);
}

void MainWindow::onModelsCleared()
{
    qCInfo(logData) << "所有车型已清空";
    ui->comboBox_model->clear();
    ui->tableWidget_models->setRowCount(0);
}

void MainWindow::addModelTableRow(const ModelManager::ModelInfo &model)
{
    int row = ui->tableWidget_models->rowCount();
    ui->tableWidget_models->insertRow(row);
    
    // 车型代码
    ui->tableWidget_models->setItem(row, 0, new QTableWidgetItem(model.code));
    
    // 车型名称
    ui->tableWidget_models->setItem(row, 1, new QTableWidgetItem(model.name));
    
    // 数量
    ui->tableWidget_models->setItem(row, 2, new QTableWidgetItem(QString::number(model.quantity)));
}

void MainWindow::removeModelTableRow(const QString &code)
{
    for (int i = 0; i < ui->tableWidget_models->rowCount(); ++i) {
        QTableWidgetItem *item = ui->tableWidget_models->item(i, 0);
        if (item && item->text() == code) {
            ui->tableWidget_models->removeRow(i);
            break;
        }
    }
}

void MainWindow::updateModelTableRow(const ModelManager::ModelInfo &model)
{
    for (int i = 0; i < ui->tableWidget_models->rowCount(); ++i) {
        QTableWidgetItem *item = ui->tableWidget_models->item(i, 0);
        if (item && item->text() == model.code) {
            ui->tableWidget_models->setItem(i, 1, new QTableWidgetItem(model.name));
            ui->tableWidget_models->setItem(i, 2, new QTableWidgetItem(QString::number(model.quantity)));
            break;
        }
    }
}

// TCP通讯相关方法
void MainWindow::onConnectToServer()
{
    QString ipAddress = ui->lineEdit_server_ip->text().trimmed();
    int port = ui->spinBox_server_port->value();
    
    qCInfo(logData) << QString("尝试连接到服务器: %1:%2").arg(ipAddress).arg(port);
    
    if (ipAddress.isEmpty()) {
        QMessageBox::warning(this, "警告", "请输入服务器IP地址！");
        ui->lineEdit_server_ip->setFocus();
        return;
    }
    
    // 禁用连接按钮，启用断开按钮
    ui->pushButton_connect->setEnabled(false);
    ui->pushButton_disconnect->setEnabled(true);
    
    // 尝试连接
    if (m_tcpClient->connectToServer(ipAddress, port)) {
        qCInfo(logData) << QString("正在连接到服务器 %1:%2...").arg(ipAddress).arg(port);
    } else {
        // 连接失败，恢复按钮状态
        ui->pushButton_connect->setEnabled(true);
        ui->pushButton_disconnect->setEnabled(false);
        qCWarning(logData) << "连接失败";
    }
}

void MainWindow::onDisconnectFromServer()
{
    qCInfo(logData) << "用户请求断开连接";
    m_tcpClient->disconnectFromServer();
}

void MainWindow::onTcpConnected()
{
    qCInfo(logData) << "TCP连接已建立";
    updateConnectionStatus();
    
    // 更新按钮状态
    ui->pushButton_connect->setEnabled(false);
    ui->pushButton_disconnect->setEnabled(true);
}

void MainWindow::onTcpDisconnected()
{
    qCInfo(logData) << "TCP连接已断开";
    updateConnectionStatus();
    
    // 更新按钮状态
    ui->pushButton_connect->setEnabled(true);
    ui->pushButton_disconnect->setEnabled(false);
}

void MainWindow::onTcpDataReceived(const QByteArray &data)
{
    QString message = QString::fromUtf8(data);
    qCInfo(logData) << QString("接收到服务器数据: %1").arg(message);
}

void MainWindow::onTcpError(const QString &error)
{
    qCWarning(logData) << QString("TCP错误: %1").arg(error);
    
    // 更新按钮状态
    ui->pushButton_connect->setEnabled(true);
    ui->pushButton_disconnect->setEnabled(false);
}

void MainWindow::onTcpHeartbeatReceived()
{
    qCDebug(logData) << "收到心跳包";
    updateConnectionStatus();
}

void MainWindow::onApplyLineConfig()
{
    qCInfo(logData) << "应用生产线配置";
    
    // 获取当前选择的生产线
    m_currentLine = ui->comboBox_current_line->currentText();
    
    // 获取ED2和ED3配置
    m_ed2Name = ui->lineEdit_ed2_name->text().trimmed();
    m_ed3Name = ui->lineEdit_ed3_name->text().trimmed();
    
    // 验证配置
    if (m_ed2Name.isEmpty() || m_ed3Name.isEmpty()) {
        QMessageBox::warning(this, "警告", "生产线名称不能为空！");
        return;
    }
    
    // 保存配置
    saveLineConfig();
    
    // 更新界面显示
    updateLineDisplayNames();
    
    QMessageBox::information(this, "成功", QString("生产线配置已应用！\n当前生产线: %1").arg(m_currentLine));
    qCInfo(logData) << QString("生产线配置已应用 - 当前:%1, ED2:%2, ED3:%3").arg(m_currentLine).arg(m_ed2Name).arg(m_ed3Name);
}

void MainWindow::updateConnectionStatus()
{
    if (m_tcpClient->isConnected()) {
        ui->label_connection_status->setText("连接状态: 已连接");
        ui->label_connection_status->setStyleSheet("color: green; font-weight: bold;");
        
        QDateTime lastHeartbeat = m_tcpClient->getLastHeartbeat();
        if (lastHeartbeat.isValid()) {
            ui->label_last_heartbeat->setText(QString("最后心跳: %1")
                                            .arg(lastHeartbeat.toString("hh:mm:ss")));
        }
    } else {
        ui->label_connection_status->setText("连接状态: 未连接");
        ui->label_connection_status->setStyleSheet("color: red; font-weight: bold;");
        ui->label_last_heartbeat->setText("最后心跳: 无");
    }
}

void MainWindow::updateLineDisplayNames()
{
    // 更新窗口标题
    QString windowTitle = QString("电泳部品数据记录软件 - %1").arg(m_currentLine);
    setWindowTitle(windowTitle);
    
    // 更新ED2线可视化标题
    ui->groupBox_ed2_visual->setTitle(QString("%1可视化").arg(m_currentLine));
    
    // 更新ED2LineWidget的标签
    ui->ed2LineWidget->updateLineLabels(m_currentLine, m_ed2Name, m_ed3Name);
    
    qCInfo(logData) << QString("界面显示名称已更新 - 当前生产线:%1").arg(m_currentLine);
}

void MainWindow::loadLineConfig()
{
    // 从配置文件加载设置（这里使用默认值，实际项目中可以保存到文件）
    ui->comboBox_current_line->setCurrentText(m_currentLine);
    ui->lineEdit_ed2_name->setText(m_ed2Name);
    ui->lineEdit_ed3_name->setText(m_ed3Name);
    
    qCInfo(logData) << "生产线配置已加载";
}

void MainWindow::saveLineConfig()
{
    // 这里可以保存到配置文件，目前只保存到内存
    qCInfo(logData) << "生产线配置已保存";
}

void MainWindow::sendRecordToServer(const DataModel::TrayRecord &record)
{
    if (!m_tcpClient->isConnected()) {
        qCDebug(logData) << "未连接到服务器，跳过发送数据";
        return;
    }
    
    // 构造JSON格式的数据
    QString jsonData = QString(R"({
        "timestamp": "%1",
        "lineName": "%2",
        "position": "%3",
        "trayType": "%4",
        "modelType": "%5",
        "operation": "%6"
    })")
    .arg(record.recordTime.toString("yyyy-MM-dd hh:mm:ss"))
    .arg(record.lineName)
    .arg(record.position)
    .arg(record.trayType)
    .arg(record.modelType)
    .arg(record.operation);
    
    if (m_tcpClient->sendString(jsonData)) {
        qCInfo(logData) << QString("数据已发送到服务器: %1").arg(record.modelType);
    } else {
        qCWarning(logData) << "发送数据到服务器失败";
    }
}