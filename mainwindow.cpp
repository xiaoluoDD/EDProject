#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "logger.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_dataModel(new DataModel(this))
    , m_dataModelED3(new DataModel(this))
    , m_modelManager(new ModelManager(this))
    , m_tcpClient(new TcpClient(this))
    , m_database(new Database(this))
    , m_totalRecords(0)
    , m_totalRecordsED3(0)
    , m_selectedColor("#4ECDC4")
    , m_isLoadingData(false)
{
    qCInfo(logUI) << "MainWindow构造函数开始";
    
    ui->setupUi(this);
    setupUI();
    setupConnections();
    setupTable();
    updateStatus();
    
    // 初始化数据库
    initializeDatabase();
    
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
    setWindowTitle("电泳部品数据记录软件");
    
    // 更新ED2可视化界面标题和标签
    ui->groupBox_ed2_visual->setTitle("ED2产线可视化");
    ui->ed2LineWidget->updateLineLabels("ED2生产线");
    
    // 更新ED3可视化界面标题和标签
    ui->groupBox_ed3_visual->setTitle("ED3产线可视化");
    ui->ed3LineWidget->updateLineLabels("ED3生产线");
    
    // 设置4宫格布局为等大
    ui->gridLayout_data_tab->setRowStretch(0, 1);  // 第一行拉伸比例1
    ui->gridLayout_data_tab->setRowStretch(1, 1);    // 第二行拉伸比例1
    ui->gridLayout_data_tab->setColumnStretch(0, 1); // 第一列拉伸比例1
    ui->gridLayout_data_tab->setColumnStretch(1, 1); // 第二列拉伸比例1
    
    // 设置ED2表格列宽
    ui->tableWidget_data->setColumnWidth(0, 150); // 记录时间
    ui->tableWidget_data->setColumnWidth(1, 80);   // 车型代码
    ui->tableWidget_data->setColumnWidth(2, 100);  // 车型名称
    ui->tableWidget_data->setColumnWidth(3, 60);   // 数量
    ui->tableWidget_data->setColumnWidth(4, 80);   // 状态
    
    // 设置ED3表格列宽（与ED2相同）
    ui->tableWidget_ed3_data->setColumnWidth(0, 150); // 记录时间
    ui->tableWidget_ed3_data->setColumnWidth(1, 80);   // 车型代码
    ui->tableWidget_ed3_data->setColumnWidth(2, 100);  // 车型名称
    ui->tableWidget_ed3_data->setColumnWidth(3, 60);   // 数量
    ui->tableWidget_ed3_data->setColumnWidth(4, 80);   // 状态
    
    // 设置状态栏
    statusBar()->showMessage("就绪");

    // 添加TCP连接状态标签到状态栏
    QLabel *tcpStatusLabel = new QLabel("TCP连接: 未连接");
    tcpStatusLabel->setObjectName("tcpStatusLabel");
    tcpStatusLabel->setStyleSheet("QLabel { color: red; font-weight: bold; padding: 2px 8px; }");
    statusBar()->addPermanentWidget(tcpStatusLabel);
    
    // 初始化连接状态
    updateConnectionStatus();
}

void MainWindow::setupConnections()
{
    // 按钮连接
    // 数据录入连接已移除（UI元素已删除）
    
    // 菜单连接
    connect(ui->action_export, &QAction::triggered, this, &MainWindow::onExportData);
    connect(ui->action_exit, &QAction::triggered, this, &MainWindow::onExit);
    
    // ED2数据模型连接
    connect(m_dataModel, &DataModel::recordAdded, this, &MainWindow::onRecordAdded);
    connect(m_dataModel, &DataModel::recordsCleared, this, &MainWindow::onRecordsCleared);
    connect(m_dataModel, &DataModel::recordCountChanged, this, &MainWindow::onRecordCountChanged);
    
    // ED3数据模型连接
    connect(m_dataModelED3, &DataModel::recordAdded, this, &MainWindow::onED3RecordAdded);
    connect(m_dataModelED3, &DataModel::recordsCleared, this, &MainWindow::onED3RecordsCleared);
    connect(m_dataModelED3, &DataModel::recordCountChanged, this, &MainWindow::onED3RecordCountChanged);
    
    // ED2线可视化连接
    connect(ui->ed2LineWidget, &ED2LineWidget::dataExited, this, &MainWindow::onED2DataExited);
    
    // ED3线可视化连接
    connect(ui->ed3LineWidget, &ED2LineWidget::dataExited, this, &MainWindow::onED3DataExited);
    
    // 车型管理连接
    connect(ui->pushButton_add_model, &QPushButton::clicked, this, &MainWindow::onAddModel);
    connect(ui->pushButton_clear_models, &QPushButton::clicked, this, &MainWindow::onClearModels);
    connect(ui->pushButton_color_picker, &QPushButton::clicked, this, &MainWindow::onColorPickerClicked);
    connect(ui->pushButton_refresh, &QPushButton::clicked, this, &MainWindow::updateModelComboBox);
    connect(m_modelManager, &ModelManager::modelAdded, this, &MainWindow::onModelAdded);
    connect(m_modelManager, &ModelManager::modelRemoved, this, &MainWindow::onModelRemoved);
    connect(m_modelManager, &ModelManager::modelUpdated, this, &MainWindow::onModelUpdated);
    connect(m_modelManager, &ModelManager::modelsCleared, this, &MainWindow::onModelsCleared);
    
    // 回车键添加记录
    // 车型下拉框连接已移除（UI元素已删除）
    
    // TCP通讯连接
    connect(ui->pushButton_connect, &QPushButton::clicked, this, &MainWindow::onConnectToServer);
    connect(ui->pushButton_disconnect, &QPushButton::clicked, this, &MainWindow::onDisconnectFromServer);
    connect(ui->pushButton_save_tcp_config, &QPushButton::clicked, this, &MainWindow::onSaveTcpConfig);
    connect(m_tcpClient, &TcpClient::connected, this, &MainWindow::onTcpConnected);
    connect(m_tcpClient, &TcpClient::disconnected, this, &MainWindow::onTcpDisconnected);
    connect(m_tcpClient, &TcpClient::dataReceived, this, &MainWindow::onTcpDataReceived);
    connect(m_tcpClient, &TcpClient::errorOccurred, this, &MainWindow::onTcpError);
    connect(m_tcpClient, &TcpClient::heartbeatReceived, this, &MainWindow::onTcpHeartbeatReceived);
    connect(m_tcpClient, &TcpClient::dataParsed, this, &MainWindow::onTcpDataParsed);
}

void MainWindow::setupTable()
{
    // 设置数据记录表格属性
    ui->tableWidget_data->setAlternatingRowColors(true);
    ui->tableWidget_data->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableWidget_data->setSortingEnabled(true);
    
    // 设置ED2数据记录表头
    QStringList headers;
    headers << "记录时间" << "车型代码" << "车型名称" << "数量" << "状态";
    ui->tableWidget_data->setHorizontalHeaderLabels(headers);
    
    // 设置ED3数据记录表格属性
    ui->tableWidget_ed3_data->setAlternatingRowColors(true);
    ui->tableWidget_ed3_data->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableWidget_ed3_data->setSortingEnabled(true);
    
    // 设置ED3数据记录表头
    QStringList ed3Headers;
    ed3Headers << "记录时间" << "车型代码" << "车型名称" << "数量" << "状态";
    ui->tableWidget_ed3_data->setHorizontalHeaderLabels(ed3Headers);
    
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
}

void MainWindow::onAddRecord()
{
    // 手动添加记录功能已移除（UI元素已删除）
    // 现在只能通过TCP通讯自动添加记录
    qCInfo(logData) << "手动添加记录功能已禁用";
}

void MainWindow::onClearTable()
{
    qCInfo(logData) << "用户请求清空表格";
    
    int ret = QMessageBox::question(this, "确认", "确定要清空所有记录吗？", 
                                   QMessageBox::Yes | QMessageBox::No);
    if (ret == QMessageBox::Yes) {
        qCInfo(logData) << "用户确认清空，开始清空数据";
        m_dataModel->clearRecords();
        m_dataModelED3->clearRecords();
        ui->ed2LineWidget->clearAllData();
        ui->ed3LineWidget->clearAllData();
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
    
    // 只有在非加载数据时才保存到数据库
    if (!m_isLoadingData) {
        saveTrayRecordToDatabase(record);
    }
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

// ED3数据相关槽函数
void MainWindow::onED3RecordAdded(const DataModel::TrayRecord &record)
{
    addED3TableRow(record);
    updateStatus();
    
    // 只有在非加载数据时才保存到数据库
    if (!m_isLoadingData) {
        saveTrayRecordToDatabase(record);
    }
}

void MainWindow::onED3RecordsCleared()
{
    ui->tableWidget_ed3_data->setRowCount(0);
    updateStatus();
}

void MainWindow::onED3RecordCountChanged(int count)
{
    m_totalRecordsED3 = count;
    updateStatus();
}

void MainWindow::onED3DataExited(const QString &modelType, const QString &quantity)
{
    qCInfo(logED2) << QString("ED3线数据退出 - 车型:%1, 数量:%2").arg(modelType).arg(quantity);
    
    // 创建取出记录
    DataModel::TrayRecord exitRecord;
    exitRecord.recordTime = QDateTime::currentDateTime();
    exitRecord.lineName = "ED3生产线";
    exitRecord.position = "出口";
    exitRecord.trayType = "满托盘";
    exitRecord.modelType = modelType;
    exitRecord.operation = "物品取出";
    
    // 添加到ED3数据模型
    m_dataModelED3->addRecord(exitRecord);
    qCInfo(logData) << QString("已添加ED3取出记录 - 车型: %1").arg(modelType);
    
    // 输出取出后的状态
    QList<::PositionData> afterData = ui->ed3LineWidget->getPositionData();
    qCInfo(logData) << "ED3取出后的位置状态:";
    for (int i = 0; i < afterData.size(); ++i) {
        const ::PositionData &pos = afterData[i];
        if (!pos.isEmpty) {
            qCInfo(logData) << QString("位置%1: %2, 数量:%3").arg(i).arg(pos.modelType).arg(pos.quantity);
        } else {
            qCInfo(logData) << QString("位置%1: 空").arg(i);
        }
    }
    
    // 保存ED3位置数据到数据库
    saveED3PositionDataToDatabase();
    
    // 更新状态栏
    statusBar()->showMessage(QString("ED3线物品取出: %1 - 数量: %2").arg(modelType).arg(quantity));
}

void MainWindow::onED2DataExited(const QString &modelType, const QString &quantity)
{
    qCInfo(logED2) << QString("ED2线数据退出 - 车型:%1, 数量:%2").arg(modelType).arg(quantity);
    
    // 创建ED2取出记录
    DataModel::TrayRecord exitRecord;
    exitRecord.recordTime = QDateTime::currentDateTime();
    exitRecord.lineName = "ED2生产线";
    exitRecord.position = "出口";
    exitRecord.trayType = "满托盘";
    exitRecord.modelType = modelType;
    exitRecord.operation = "物品取出";
    
    // 添加到ED2数据模型
    m_dataModel->addRecord(exitRecord);
    qCInfo(logData) << QString("已添加ED2取出记录 - 车型: %1").arg(modelType);
    
    // 输出取出后的状态
    QList<::PositionData> afterData = ui->ed2LineWidget->getPositionData();
    qCInfo(logData) << "取出后的位置状态:";
    for (int i = 0; i < afterData.size(); ++i) {
        const ::PositionData &pos = afterData[i];
        if (!pos.isEmpty) {
            qCInfo(logData) << QString("位置%1: %2, 数量:%3").arg(i).arg(pos.modelType).arg(pos.quantity);
        } else {
            qCInfo(logData) << QString("位置%1: 空").arg(i);
        }
    }
    
    // 保存位置数据到数据库
    savePositionDataToDatabase();
    
    // 更新状态栏
    statusBar()->showMessage(QString("ED2线物品取出: %1 - 数量: %2").arg(modelType).arg(quantity));
}

void MainWindow::addTableRow(const DataModel::TrayRecord &record)
{
    int row = ui->tableWidget_data->rowCount();
    ui->tableWidget_data->insertRow(row);
    
    // 记录时间
    ui->tableWidget_data->setItem(row, 0, new QTableWidgetItem(record.recordTime.toString("yyyy-MM-dd hh:mm:ss")));
    
    // 车型代码 - 从车型名称中提取代码（需要从ModelManager获取）
    QString modelCode = "";
    QList<ModelManager::ModelInfo> models = m_modelManager->getAllModels();
    for (const auto &model : models) {
        if (model.name == record.modelType) {
            modelCode = model.code;
            break;
        }
    }
    ui->tableWidget_data->setItem(row, 1, new QTableWidgetItem(modelCode));
    
    // 车型名称
    ui->tableWidget_data->setItem(row, 2, new QTableWidgetItem(record.modelType));
    
    // 数量 - 从车型信息中获取
    int quantity = 0;
    for (const auto &model : models) {
        if (model.name == record.modelType) {
            quantity = model.quantity;
            break;
        }
    }
    ui->tableWidget_data->setItem(row, 3, new QTableWidgetItem(QString::number(quantity)));
    
    // 状态 - 根据操作类型显示
    QString status = "";
    if (record.operation.contains("送入") || record.operation.contains("投入")) {
        status = "进入";
    } else if (record.operation.contains("送出") || record.operation.contains("取出")) {
        status = "取出";
    } else {
        status = record.operation;
    }
    ui->tableWidget_data->setItem(row, 4, new QTableWidgetItem(status));
}

void MainWindow::addED3TableRow(const DataModel::TrayRecord &record)
{
    int row = ui->tableWidget_ed3_data->rowCount();
    ui->tableWidget_ed3_data->insertRow(row);
    
    // 记录时间
    ui->tableWidget_ed3_data->setItem(row, 0, new QTableWidgetItem(record.recordTime.toString("yyyy-MM-dd hh:mm:ss")));
    
    // 车型代码 - 从车型名称中提取代码（需要从ModelManager获取）
    QString modelCode = "";
    QList<ModelManager::ModelInfo> models = m_modelManager->getAllModels();
    for (const auto &model : models) {
        if (model.name == record.modelType) {
            modelCode = model.code;
            break;
        }
    }
    ui->tableWidget_ed3_data->setItem(row, 1, new QTableWidgetItem(modelCode));
    
    // 车型名称
    ui->tableWidget_ed3_data->setItem(row, 2, new QTableWidgetItem(record.modelType));
    
    // 数量 - 从车型信息中获取
    int quantity = 0;
    for (const auto &model : models) {
        if (model.name == record.modelType) {
            quantity = model.quantity;
            break;
        }
    }
    ui->tableWidget_ed3_data->setItem(row, 3, new QTableWidgetItem(QString::number(quantity)));
    
    // 状态 - 根据操作类型显示
    QString status = "";
    if (record.operation.contains("送入") || record.operation.contains("投入")) {
        status = "进入";
    } else if (record.operation.contains("送出") || record.operation.contains("取出")) {
        status = "取出";
    } else {
        status = record.operation;
    }
    ui->tableWidget_ed3_data->setItem(row, 4, new QTableWidgetItem(status));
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
    // 状态栏显示ED2和ED3记录总数
    statusBar()->showMessage(QString("ED2记录: %1 | ED3记录: %2").arg(m_totalRecords).arg(m_totalRecordsED3));
}

void MainWindow::updateModelComboBox()
{
    // 车型下拉框已移除（UI元素已删除）
    // 此方法保留为空实现，避免编译错误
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
    
    if (m_modelManager->addModel(code, name, quantity, m_selectedColor)) {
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

void MainWindow::onColorPickerClicked()
{
    QColor currentColor = QColor(m_selectedColor);
    QColor newColor = QColorDialog::getColor(currentColor, this, "选择车型颜色");
    
    if (newColor.isValid()) {
        m_selectedColor = newColor.name();
        // 更新颜色选择按钮的样式
        ui->pushButton_color_picker->setStyleSheet(
            QString("QPushButton { background-color: %1; color: white; border: 2px solid #333; border-radius: 3px; font-weight: bold; }")
            .arg(m_selectedColor));
        qCInfo(logData) << QString("颜色已选择: %1").arg(m_selectedColor);
    }
}

void MainWindow::onModelAdded(const ModelManager::ModelInfo &model)
{
    qCInfo(logData) << QString("车型已添加 - 代码:%1, 名称:%2").arg(model.code).arg(model.name);
    updateModelComboBox();
    
    // 只有在非加载数据时才添加到表格和保存到数据库
    if (!m_isLoadingData) {
        addModelTableRow(model);
        saveModelInfoToDatabase(model);
    }
}

void MainWindow::onModelRemoved(const QString &code)
{
    qCInfo(logData) << QString("车型已移除 - 代码:%1").arg(code);
    updateModelComboBox();
    removeModelTableRow(code);
    
    // 从数据库删除
    if (m_database->deleteModelInfo(code)) {
        qCInfo(logData) << "车型已从数据库删除";
    } else {
        qCWarning(logData) << "车型数据库删除失败";
    }
}

void MainWindow::onModelUpdated(const ModelManager::ModelInfo &model)
{
    qCInfo(logData) << QString("车型已更新 - 代码:%1, 名称:%2").arg(model.code).arg(model.name);
    updateModelTableRow(model);
}

void MainWindow::onModelsCleared()
{
    qCInfo(logData) << "所有车型已清空";
    // ui->comboBox_model->clear(); // UI元素已删除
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
    
    // 颜色
    QTableWidgetItem *colorItem = new QTableWidgetItem(model.color);
    colorItem->setBackground(QColor(model.color));
    colorItem->setForeground(QColor(model.color).lightness() > 128 ? Qt::black : Qt::white);
    ui->tableWidget_models->setItem(row, 3, colorItem);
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
            
            // 更新颜色
            QTableWidgetItem *colorItem = new QTableWidgetItem(model.color);
            colorItem->setBackground(QColor(model.color));
            colorItem->setForeground(QColor(model.color).lightness() > 128 ? Qt::black : Qt::white);
            ui->tableWidget_models->setItem(i, 3, colorItem);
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

void MainWindow::onSaveTcpConfig()
{
    qCInfo(logData) << "保存TCP配置";
    
    // 获取UI中的配置值
    QString serverHost = ui->lineEdit_server_ip->text().trimmed();
    int serverPort = ui->spinBox_server_port->value();
    
    // 验证配置
    if (serverHost.isEmpty()) {
        QMessageBox::warning(this, "警告", "服务器IP地址不能为空！");
        return;
    }
    
    // 创建TCP配置对象
    TcpConfig config;
    config.serverHost = serverHost;
    config.serverPort = serverPort;
    config.heartbeatInterval = 30000; // 默认30秒
    config.reconnectInterval = 5000;   // 默认5秒
    config.autoReconnect = true;      // 默认自动重连
    config.lastConnected = QDateTime::currentDateTime();
    
    // 保存到数据库
    if (m_database->saveTcpConfig(config)) {
        QMessageBox::information(this, "成功", "TCP配置已保存到数据库！");
        qCInfo(logData) << QString("TCP配置已保存 - 服务器:%1:%2").arg(serverHost).arg(serverPort);
    } else {
        QMessageBox::critical(this, "错误", "TCP配置保存失败！");
        qCWarning(logData) << "TCP配置保存失败";
    }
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

void MainWindow::updateConnectionStatus()
{
    // 更新TCP连接状态标签
    QLabel *tcpStatusLabel = statusBar()->findChild<QLabel*>("tcpStatusLabel");
    if (tcpStatusLabel) {
        if (m_tcpClient->isConnected()) {
            tcpStatusLabel->setText("TCP连接: 已连接");
            tcpStatusLabel->setStyleSheet("QLabel { color: green; font-weight: bold; padding: 2px 8px; }");
        } else {
            tcpStatusLabel->setText("TCP连接: 未连接");
            tcpStatusLabel->setStyleSheet("QLabel { color: red; font-weight: bold; padding: 2px 8px; }");
        }
    }
    
    // 更新原有的连接状态标签（如果存在）
    if (ui->label_connection_status) {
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

void MainWindow::onTcpDataParsed(unsigned char status1, unsigned int value1, unsigned int value2,
                                unsigned char status2, unsigned int value3, unsigned int value4, const QString &timestamp)
{
    qCInfo(logData) << QString("TCP数据解析完成 - 状态1: 0x%1, 值1: %2, 值2: %3, 状态2: 0x%4, 值3: %5, 值4: %6")
                    .arg(status1, 2, 16, QChar('0')).arg(value1).arg(value2)
                    .arg(status2, 2, 16, QChar('0')).arg(value3).arg(value4);
    
    // 优先处理出口操作（第6字节为01）
    if (status2 == 0x01) {
        qCInfo(logData) << "检测到出口操作，取出最靠近出口的物品";
        
        // 从ED2和ED3可视化界面取出最靠近出口的物品
        bool ed2Removed = ui->ed2LineWidget->removeDataAtExit();
        bool ed3Removed = ui->ed3LineWidget->removeDataAtExit();
        
        if (ed2Removed || ed3Removed) {
            qCInfo(logData) << "物品已从出口取出";
        } else {
            qCWarning(logData) << "没有物品可以取出";
        }
        
        // 出口操作时不处理入口操作
        return;
    }
    
    // 处理状态1的数据（满托盘相关）
    if (status1 != 0x00) {
        QString statusDesc1;
        QString trayType1;
        QString position1;
        
        switch (status1) {
            case 0x01:
                statusDesc1 = "满托送入";
                trayType1 = "满托盘";
                position1 = "入口";
                break;
            case 0x04:
                statusDesc1 = "满托送出";
                trayType1 = "满托盘";
                position1 = "出口";
                break;
            default:
                statusDesc1 = QString("未知状态(0x%1)").arg(status1, 2, 16, QChar('0'));
                break;
        }
        
        if (!statusDesc1.isEmpty()) {
            // 检查车型代码绑定
            QString modelCode = QString::number(value1);
            if (m_modelManager->hasModel(modelCode)) {
                // 车型已绑定，获取车型信息
                ModelManager::ModelInfo modelInfo = m_modelManager->getModelInfo(modelCode);
                
                // 创建ED2记录
                DataModel::TrayRecord record1;
                record1.recordTime = QDateTime::fromString(timestamp, "yyyy-MM-dd hh:mm:ss");
                record1.lineName = "ED2生产线";
                record1.position = position1;
                record1.trayType = trayType1;
                record1.modelType = modelInfo.name;
                record1.operation = statusDesc1;
                
                // 创建ED3记录
                DataModel::TrayRecord record1ED3;
                record1ED3.recordTime = QDateTime::fromString(timestamp, "yyyy-MM-dd hh:mm:ss");
                record1ED3.lineName = "ED3生产线";
                record1ED3.position = position1;
                record1ED3.trayType = trayType1;
                record1ED3.modelType = modelInfo.name;
                record1ED3.operation = statusDesc1;
                
                // 同时添加到ED2和ED3数据模型
                m_dataModel->addRecord(record1);
                m_dataModelED3->addRecord(record1ED3);
                
                qCInfo(logData) << QString("已添加满托盘记录 - ED2和ED3 - 车型: %1, 操作: %2").arg(modelInfo.name).arg(statusDesc1);
                
                // 如果是入口数据，同时更新ED2和ED3可视化界面
                if (position1 == "入口") {
                    ui->ed2LineWidget->addDataAtEntry(modelInfo.name, modelInfo.quantity, modelInfo.color);
                    ui->ed3LineWidget->addDataAtEntry(modelInfo.name, modelInfo.quantity, modelInfo.color);
                    qCInfo(logED2) << QString("ED2和ED3可视化界面已更新 - 车型:%1, 数量:%2, 颜色:%3")
                                   .arg(modelInfo.name).arg(modelInfo.quantity).arg(modelInfo.color);
                    
                    // 保存位置数据到数据库
                    savePositionDataToDatabase();
                    saveED3PositionDataToDatabase();
                }
            } else {
                // 车型未绑定，弹窗提示
                QString message = QString("车型代码未绑定！\n\n车型代码: %1 (十进制)\n请先在车型管理中添加此车型代码").arg(value1);
                QMessageBox::warning(this, "车型未绑定", message);
                qCWarning(logData) << QString("车型代码未绑定 - 代码: %1").arg(value1);
            }
        }
    }
    
    // 处理状态2的数据（空托盘相关）
    if (status2 != 0x00) {
        QString statusDesc2;
        QString trayType2;
        QString position2;
        
        switch (status2) {
            case 0x01:
                statusDesc2 = "空托送入";
                trayType2 = "空托盘";
                position2 = "入口";
                break;
            case 0x04:
                statusDesc2 = "空托送出";
                trayType2 = "空托盘";
                position2 = "出口";
                break;
            default:
                statusDesc2 = QString("未知状态(0x%1)").arg(status2, 2, 16, QChar('0'));
                break;
        }
        
        if (!statusDesc2.isEmpty()) {
            // 检查车型代码绑定
            QString modelCode = QString::number(value3);
            if (m_modelManager->hasModel(modelCode)) {
                // 车型已绑定，获取车型信息
                ModelManager::ModelInfo modelInfo = m_modelManager->getModelInfo(modelCode);
                
                // 创建ED2记录
                DataModel::TrayRecord record3;
                record3.recordTime = QDateTime::fromString(timestamp, "yyyy-MM-dd hh:mm:ss");
                record3.lineName = "ED2生产线";
                record3.position = position2;
                record3.trayType = trayType2;
                record3.modelType = modelInfo.name;
                record3.operation = statusDesc2;
                
                // 创建ED3记录
                DataModel::TrayRecord record3ED3;
                record3ED3.recordTime = QDateTime::fromString(timestamp, "yyyy-MM-dd hh:mm:ss");
                record3ED3.lineName = "ED3生产线";
                record3ED3.position = position2;
                record3ED3.trayType = trayType2;
                record3ED3.modelType = modelInfo.name;
                record3ED3.operation = statusDesc2;
                
                // 同时添加到ED2和ED3数据模型
                m_dataModel->addRecord(record3);
                m_dataModelED3->addRecord(record3ED3);
                
                qCInfo(logData) << QString("已添加空托盘记录 - ED2和ED3 - 车型: %1, 操作: %2").arg(modelInfo.name).arg(statusDesc2);
                
                // 如果是入口数据，同时更新ED2和ED3可视化界面
                if (position2 == "入口") {
                    ui->ed2LineWidget->addDataAtEntry(modelInfo.name, modelInfo.quantity, modelInfo.color);
                    ui->ed3LineWidget->addDataAtEntry(modelInfo.name, modelInfo.quantity, modelInfo.color);
                    qCInfo(logED2) << QString("ED2和ED3可视化界面已更新 - 车型:%1, 数量:%2, 颜色:%3")
                                   .arg(modelInfo.name).arg(modelInfo.quantity).arg(modelInfo.color);
                    
                    // 保存位置数据到数据库
                    savePositionDataToDatabase();
                    saveED3PositionDataToDatabase();
                }
            } else {
                // 车型未绑定，弹窗提示
                QString message = QString("车型代码未绑定！\n\n车型代码: %1 (十进制)\n请先在车型管理中添加此车型代码").arg(value3);
                QMessageBox::warning(this, "车型未绑定", message);
                qCWarning(logData) << QString("车型代码未绑定 - 代码: %1").arg(value3);
            }
        }
    }
    
    // 更新状态栏
    statusBar()->showMessage(QString("TCP数据解析完成 - %1").arg(timestamp));
}

// 数据库相关方法实现
void MainWindow::initializeDatabase()
{
    qCInfo(logData) << "初始化数据库";
    
    if (!m_database->initialize()) {
        qCCritical(logData) << "数据库初始化失败";
        QMessageBox::critical(this, "数据库错误", "数据库初始化失败，程序可能无法正常工作！");
        return;
    }
    
    qCInfo(logData) << "数据库初始化成功";
    
    // 从数据库加载数据
    loadDataFromDatabase();
}

void MainWindow::loadDataFromDatabase()
{
    qCInfo(logData) << "从数据库加载数据";
    
    // 设置加载数据标志
    m_isLoadingData = true;
    
    // 加载车型信息
    QList<ModelInfo> models = m_database->loadModelInfos();
    for (const ModelInfo &model : models) {
        ModelManager::ModelInfo modelInfo;
        modelInfo.code = model.code;
        modelInfo.name = model.name;
        modelInfo.quantity = model.quantity;
        modelInfo.color = model.color;
        
        m_modelManager->addModel(modelInfo.code, modelInfo.name, modelInfo.quantity, modelInfo.color);
        addModelTableRow(modelInfo);
    }
    
    // 加载数据记录，分别从ED2和ED3的表加载
    // 加载ED2数据记录
    QList<TrayRecord> ed2Records = m_database->loadTrayRecords("ED2");
    for (const TrayRecord &record : ed2Records) {
        DataModel::TrayRecord trayRecord;
        trayRecord.recordTime = record.recordTime;
        trayRecord.lineName = record.lineName;
        trayRecord.position = record.position;
        trayRecord.trayType = record.trayType;
        trayRecord.modelType = record.modelType;
        trayRecord.operation = record.operation;
        
        m_dataModel->addRecord(trayRecord);
    }
    
    // 加载ED3数据记录
    QList<TrayRecord> ed3Records = m_database->loadTrayRecords("ED3");
    for (const TrayRecord &record : ed3Records) {
        DataModel::TrayRecord trayRecord;
        trayRecord.recordTime = record.recordTime;
        trayRecord.lineName = record.lineName;
        trayRecord.position = record.position;
        trayRecord.trayType = record.trayType;
        trayRecord.modelType = record.modelType;
        trayRecord.operation = record.operation;
        
        m_dataModelED3->addRecord(trayRecord);
    }
    
    // 加载位置数据
    loadPositionDataFromDatabase();
    loadED3PositionDataFromDatabase();
    
    // 加载TCP配置
    loadTcpConfigFromDatabase();
    
    // 重置加载数据标志
    m_isLoadingData = false;
    
    qCInfo(logData) << "数据加载完成";
}

void MainWindow::saveDataToDatabase()
{
    qCInfo(logData) << "保存数据到数据库";
    
    // 保存位置数据
    savePositionDataToDatabase();
    saveED3PositionDataToDatabase();
    
    // 保存TCP配置
    saveTcpConfigToDatabase();
    
    qCInfo(logData) << "数据保存完成";
}

void MainWindow::saveTrayRecordToDatabase(const DataModel::TrayRecord &record)
{
    TrayRecord dbRecord;
    dbRecord.recordTime = record.recordTime;
    dbRecord.lineName = record.lineName;
    dbRecord.position = record.position;
    dbRecord.trayType = record.trayType;
    dbRecord.modelType = record.modelType;
    dbRecord.operation = record.operation;
    
    // 从车型信息中获取车型代码和数量
    QString modelCode = "";
    int quantity = 0;
    QString status = "";
    
    for (const auto &model : m_modelManager->getAllModels()) {
        if (model.name == record.modelType) {
            modelCode = model.code;
            quantity = model.quantity;
            break;
        }
    }
    
    // 判断状态
    if (record.operation.contains("送入") || record.operation.contains("投入")) {
        status = "进入";
    } else if (record.operation.contains("送出") || record.operation.contains("取出")) {
        status = "取出";
    } else {
        status = record.operation;
    }
    
    dbRecord.modelCode = modelCode;
    dbRecord.quantity = quantity;
    dbRecord.status = status;
    
    // 根据lineName确定保存到哪个表
    QString lineName = "ED2";
    if (record.lineName.contains("ED3", Qt::CaseInsensitive)) {
        lineName = "ED3";
    }
    
    if (m_database->saveTrayRecord(dbRecord, lineName)) {
        qCInfo(logData) << QString("%1数据记录已保存到数据库").arg(lineName);
    } else {
        qCWarning(logData) << QString("%1数据记录保存失败").arg(lineName);
    }
}

void MainWindow::saveModelInfoToDatabase(const ModelManager::ModelInfo &model)
{
    ModelInfo dbModel;
    dbModel.code = model.code;
    dbModel.name = model.name;
    dbModel.quantity = model.quantity;
    dbModel.color = model.color;
    
    if (m_database->saveModelInfo(dbModel)) {
        qCInfo(logData) << "车型信息已保存到数据库";
    } else {
        qCWarning(logData) << "车型信息保存失败";
    }
}

void MainWindow::savePositionDataToDatabase()
{
    qCInfo(logData) << "保存ED2位置数据到数据库";
    
    // 先清空ED2的位置数据（position 0-29）
    if (!m_database->clearPositionDataRange(0, 30, "ED2")) {
        qCWarning(logData) << "清空ED2位置数据失败";
    }
    
    // 获取ED2LineWidget的位置数据
    QList<PositionData> positionData = ui->ed2LineWidget->getPositionData();
    qCInfo(logData) << QString("获取到%1个ED2位置数据").arg(positionData.size());
    
    // 保存每个位置的数据（ED2使用0-29）
    int savedCount = 0;
    for (const PositionData &data : positionData) {
        if (!data.isEmpty) {
            m_database->savePositionData(data, data.position, "ED2");  // ED2位置：0-29
            qCInfo(logData) << QString("保存ED2位置%1数据 - 车型:%2, 数量:%3").arg(data.position).arg(data.modelType).arg(data.quantity);
            savedCount++;
        }
    }
    
    qCInfo(logData) << QString("ED2位置数据保存完成，共保存%1个位置").arg(savedCount);
}

void MainWindow::saveED3PositionDataToDatabase()
{
    qCInfo(logData) << "保存ED3位置数据到数据库";
    
    // 先清空ED3的位置数据（position 0-29）
    if (!m_database->clearPositionDataRange(0, 30, "ED3")) {
        qCWarning(logData) << "清空ED3位置数据失败";
    }
    
    // 获取ED3LineWidget的位置数据
    QList<PositionData> positionData = ui->ed3LineWidget->getPositionData();
    qCInfo(logData) << QString("获取到%1个ED3位置数据").arg(positionData.size());
    
    // 保存每个位置的数据（ED3也使用0-29，存储在独立的ed3_position_data表中）
    int savedCount = 0;
    for (const PositionData &data : positionData) {
        if (!data.isEmpty) {
            m_database->savePositionData(data, data.position, "ED3");  // ED3位置：0-29
            qCInfo(logData) << QString("保存ED3位置%1数据 - 车型:%2, 数量:%3").arg(data.position).arg(data.modelType).arg(data.quantity);
            savedCount++;
        }
    }
    
    qCInfo(logData) << QString("ED3位置数据保存完成，共保存%1个位置").arg(savedCount);
}

void MainWindow::loadPositionDataFromDatabase()
{
    qCInfo(logData) << "从数据库加载ED2位置数据";
    
    // 直接从ed2_position_data表加载数据
    QList<PositionData> ed2Positions = m_database->loadPositionData("ED2");
    
    qCInfo(logData) << QString("从数据库加载了%1个ED2位置数据").arg(ed2Positions.size());
    
    // 恢复位置数据到ED2LineWidget
    if (!ed2Positions.isEmpty()) {
        ui->ed2LineWidget->setPositionData(ed2Positions);
        qCInfo(logData) << QString("已恢复%1个ED2位置的数据").arg(ed2Positions.size());
    } else {
        qCInfo(logData) << "没有找到ED2位置数据";
    }
    
    qCInfo(logData) << "ED2位置数据加载完成";
}

void MainWindow::loadED3PositionDataFromDatabase()
{
    qCInfo(logData) << "从数据库加载ED3位置数据";
    
    // 直接从ed3_position_data表加载数据
    QList<PositionData> ed3Positions = m_database->loadPositionData("ED3");
    
    qCInfo(logData) << QString("从数据库加载了%1个ED3位置数据").arg(ed3Positions.size());
    
    // 恢复位置数据到ED3LineWidget
    if (!ed3Positions.isEmpty()) {
        ui->ed3LineWidget->setPositionData(ed3Positions);
        qCInfo(logData) << QString("已恢复%1个ED3位置的数据").arg(ed3Positions.size());
    } else {
        qCInfo(logData) << "没有找到ED3位置数据";
    }
    
    qCInfo(logData) << "ED3位置数据加载完成";
}

void MainWindow::saveTcpConfigToDatabase()
{
    qCInfo(logData) << "保存TCP配置到数据库";
    
    TcpConfig config;
    config.serverHost = "localhost"; // 从UI获取
    config.serverPort = 8080; // 从UI获取
    config.heartbeatInterval = 30000; // 从UI获取
    config.reconnectInterval = 5000; // 从UI获取
    config.autoReconnect = true; // 从UI获取
    config.lastConnected = QDateTime::currentDateTime();
    
    if (m_database->saveTcpConfig(config)) {
        qCInfo(logData) << "TCP配置已保存到数据库";
    } else {
        qCWarning(logData) << "TCP配置保存失败";
    }
}

void MainWindow::loadTcpConfigFromDatabase()
{
    qCInfo(logData) << "从数据库加载TCP配置";
    
    TcpConfig config = m_database->loadTcpConfig();
    
    // 应用TCP配置到UI
    if (!config.serverHost.isEmpty()) {
        ui->lineEdit_server_ip->setText(config.serverHost);
    }
    if (config.serverPort > 0) {
        ui->spinBox_server_port->setValue(config.serverPort);
    }
    
    // 自动连接TCP（如果配置有效）
    if (!config.serverHost.isEmpty() && config.serverPort > 0) {
        qCInfo(logData) << "检测到有效TCP配置，尝试自动连接";
        
        // 延迟1秒后自动连接，确保UI完全初始化
        QTimer::singleShot(1000, this, [this, config]() {
            qCInfo(logData) << QString("自动连接TCP服务器: %1:%2").arg(config.serverHost).arg(config.serverPort);
            m_tcpClient->connectToServer(config.serverHost, config.serverPort);
        });
    } else {
        qCInfo(logData) << "未找到有效TCP配置，跳过自动连接";
    }
    
    qCInfo(logData) << "TCP配置加载完成";
}
