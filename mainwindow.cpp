#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "logger.h"
#include "agtslottabledelegate.h"
#include <QApplication>
#include <QHeaderView>
#include <QMenu>
#include <QCursor>
#include <QPoint>
#include <QInputDialog>
#include <QLineEdit>
#include <algorithm>
#include <QSettings>
#include <QDir>
#include <QCoreApplication>
#include <QSqlDatabase>
#include <QFileInfo>
#include <QFile>
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonArray>
#include <QCloseEvent>
#include <QStringDecoder>
#include <QVector>
#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace {

const QMap<int, QString> warehouseHeaderKeys = {
    {2, "WarehouseHeaders/maximum"},
    {3, "WarehouseHeaders/standard"},
    {4, "WarehouseHeaders/minimum"},
    {5, "WarehouseHeaders/warning"}
};

QString configFilePath()
{
    return QDir(QCoreApplication::applicationDirPath()).filePath("config.ini");
}

bool extractCompleteJsonObject(QByteArray &buffer, QByteArray &jsonOut)
{
    while (!buffer.isEmpty() && buffer.at(0) != '{') {
        buffer.remove(0, 1);
    }
    if (buffer.isEmpty()) {
        return false;
    }

    int depth = 0;
    bool inString = false;
    bool escape = false;
    for (int i = 0; i < buffer.size(); ++i) {
        const char c = buffer.at(i);
        if (inString) {
            if (escape) {
                escape = false;
            } else if (c == '\\') {
                escape = true;
            } else if (c == '"') {
                inString = false;
            }
            continue;
        }
        if (c == '"') {
            inString = true;
            continue;
        }
        if (c == '{') {
            ++depth;
        } else if (c == '}') {
            --depth;
            if (depth == 0) {
                jsonOut = buffer.left(i + 1);
                buffer.remove(0, i + 1);
                return true;
            }
        }
    }
    return false;
}

#ifdef Q_OS_WIN
QByteArray convertCodePageToUtf8(const QByteArray &data, unsigned int codePage)
{
    if (data.isEmpty()) {
        return data;
    }

    const int wideLen = MultiByteToWideChar(codePage, 0, data.constData(), data.size(), nullptr, 0);
    if (wideLen <= 0) {
        return {};
    }

    QVector<wchar_t> wide(wideLen, L'\0');
    if (MultiByteToWideChar(codePage, 0, data.constData(), data.size(), wide.data(), wideLen) <= 0) {
        return {};
    }

    const int utf8Len = WideCharToMultiByte(CP_UTF8, 0, wide.constData(), wideLen, nullptr, 0, nullptr, nullptr);
    if (utf8Len <= 0) {
        return {};
    }

    QByteArray utf8(utf8Len, '\0');
    if (WideCharToMultiByte(CP_UTF8, 0, wide.constData(), wideLen, utf8.data(), utf8Len, nullptr, nullptr) <= 0) {
        return {};
    }
    return utf8;
}
#endif

QJsonDocument parseServerJsonDocument(const QByteArray &data, QJsonParseError *error)
{
    QJsonDocument doc = QJsonDocument::fromJson(data, error);
    if (error->error == QJsonParseError::NoError && doc.isObject()) {
        return doc;
    }

#ifdef Q_OS_WIN
    const struct {
        unsigned int codePage;
        const char *name;
    } codePages[] = {
        {54936, "GB18030"},
        {936, "GBK"},
        {CP_ACP, "SystemACP"},
    };

    for (const auto &page : codePages) {
        const QByteArray utf8 = convertCodePageToUtf8(data, page.codePage);
        if (utf8.isEmpty()) {
            qCDebug(logData) << QString("服务端JSON %1 转UTF-8失败").arg(QString::fromLatin1(page.name));
            continue;
        }
        doc = QJsonDocument::fromJson(utf8, error);
        if (error->error == QJsonParseError::NoError && doc.isObject()) {
            qCInfo(logData) << QString("服务端JSON使用 %1 编码解析成功").arg(QString::fromLatin1(page.name));
            return doc;
        }
        qCDebug(logData) << QString("服务端JSON %1 解码后仍无法解析: %2")
                            .arg(QString::fromLatin1(page.name))
                            .arg(error->errorString());
    }
#else
    const char *encodings[] = {"GB18030", "GBK", "GB2312"};
    for (const char *encoding : encodings) {
        QStringDecoder decoder(encoding);
        if (!decoder.isValid()) {
            qCDebug(logData) << QString("服务端JSON编码 %1 不可用").arg(QString::fromLatin1(encoding));
            continue;
        }
        const QString text = decoder.decode(data);
        if (decoder.hasError()) {
            qCDebug(logData) << QString("服务端JSON %1 解码失败").arg(QString::fromLatin1(encoding));
            continue;
        }
        doc = QJsonDocument::fromJson(text.toUtf8(), error);
        if (error->error == QJsonParseError::NoError && doc.isObject()) {
            qCInfo(logData) << QString("服务端JSON使用 %1 编码解析成功").arg(QString::fromLatin1(encoding));
            return doc;
        }
    }
#endif

    // 最后尝试本地8位编码（中文 Windows 通常为 GBK）
    const QString localText = QString::fromLocal8Bit(data);
    if (!localText.isEmpty()) {
        doc = QJsonDocument::fromJson(localText.toUtf8(), error);
        if (error->error == QJsonParseError::NoError && doc.isObject()) {
            qCInfo(logData) << "服务端JSON使用 Local8Bit 编码解析成功";
            return doc;
        }
    }

    return doc;
}

} // namespace

// 定义默认密码常量（底层不可修改密码）
const QString MainWindow::DEFAULT_WAREHOUSE_PASSWORD = "666888";

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_dataModel(new DataModel(this))
    , m_dataModelED3(new DataModel(this))
    , m_modelManager(new ModelManager(this))
    , m_tcpWorkerThread(new TcpWorkerThread(this))
    , m_serverTcpWorkerThread(new TcpWorkerThread(this))
    , m_database(new Database(this))
    , m_totalRecords(0)
    , m_totalRecordsED3(0)
    , m_isLoadingData(false)
    , m_warehouseEditEnabled(false)
    , m_modelEditEnabled(false)
    , m_tcpConnected(false)
    , m_serverTcpConnected(false)
    , m_plcDisconnectCount(0)
    , m_serverDisconnectCount(0)
    , m_agtClientDisconnectCount(0)
    , m_pickupIsDayShift(true)  // 默认白班
    , m_pickupShiftAutoMode(true)  // 默认自动模式
    , m_pickupShiftTimer(new QTimer(this))
    , m_currentShiftIsDayShift(true)  // 默认早班
    , m_shiftCheckTimer(new QTimer(this))
    , m_reportTimer(new QTimer(this))
    , m_reportStep(0)
    , m_serverHeartbeatTimer(new QTimer(this))
    , m_serverHeartbeatResponseTimer(new QTimer(this))
    , m_serverHeartbeatRetryCount(0)
    , m_agtTcpServer(new QTcpServer(this))
    , m_lastEd2Status(0)
    , m_lastEd3Status(0)
    , m_lastAssemblyStatus(0)
    , m_previousTabIndex(0)
    , m_isVerifyingPassword(false)
{
    qCInfo(logUI) << "MainWindow构造函数开始";
    
    // 初始化AGT滑槽状态跟踪（6个字节，初始值都为0）
    m_lastAgtSlotStatuses.clear();
    for (int i = 0; i < 6; i++) {
        m_lastAgtSlotStatuses.append(0);
    }
    
    ui->setupUi(this);
    setupUI();
    setupConnections();
    setupTable();
    setupTableFilter();
    updateStatus();
    
    // 从配置文件加载数据库配置
    loadDatabaseConfigFromFile();
    
    // 初始化数据库
    initializeDatabase();
    
    qCInfo(logUI) << "MainWindow初始化完成";
}

MainWindow::~MainWindow()
{
    qCInfo(logUI) << "MainWindow析构函数开始";
    
    // 注意：资源清理应该在closeEvent中完成
    // 这里只作为最后的保障，确保资源被清理
    
    // 停止所有定时器
    if (m_reportTimer) {
        m_reportTimer->stop();
    }
    if (m_shiftCheckTimer) {
        m_shiftCheckTimer->stop();
    }
    if (m_pickupShiftTimer) {
        m_pickupShiftTimer->stop();
    }
    
    // 停止定时上报
    stopPeriodicReport();
    
    // 停止AGT指令TCP服务端
    stopAgtTcpServer();
    
    // 停止TCP工作线程（如果还在运行）
    if (m_tcpWorkerThread && m_tcpWorkerThread->isRunning()) {
        m_tcpWorkerThread->stop();
        m_tcpWorkerThread->wait(1000);  // 等待1秒
    }
    
    if (m_serverTcpWorkerThread && m_serverTcpWorkerThread->isRunning()) {
        m_serverTcpWorkerThread->stop();
        m_serverTcpWorkerThread->wait(1000);  // 等待1秒
    }
    
    delete ui;
    qCInfo(logUI) << "MainWindow析构完成";
}

void MainWindow::bringToForeground()
{
    show();
    if (isMinimized()) {
        showNormal();
    }
    raise();
    activateWindow();
}

void MainWindow::setupUI()
{
    // 设置窗口属性
    setWindowTitle("电泳部品数据记录软件");
    
    // 设置所有QGroupBox标题居中
    QString groupBoxStyle = R"(
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top center;
            padding: 0 5px;
        }
    )";
    
    // 为所有QGroupBox应用样式
    QList<QGroupBox*> groupBoxes = findChildren<QGroupBox*>();
    for (QGroupBox* groupBox : groupBoxes) {
        groupBox->setStyleSheet(groupBoxStyle);
    }
    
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
    ui->tableWidget_data->setColumnWidth(0, 135); // 记录时间（缩短但保证完整显示）
    ui->tableWidget_data->setColumnWidth(1, 70);   // 车型代码（缩短但保证完整显示）
    ui->tableWidget_data->setColumnWidth(2, 80);  // 车型名称（缩短）
    ui->tableWidget_data->setColumnWidth(3, 50);   // 数量（缩短）
    ui->tableWidget_data->setColumnWidth(4, 60);   // 状态（缩短）
    
    // 设置ED3表格列宽（与ED2相同）
    ui->tableWidget_ed3_data->setColumnWidth(0, 135); // 记录时间（缩短但保证完整显示）
    ui->tableWidget_ed3_data->setColumnWidth(1, 70);   // 车型代码（缩短但保证完整显示）
    ui->tableWidget_ed3_data->setColumnWidth(2, 80);  // 车型名称（缩短）
    ui->tableWidget_ed3_data->setColumnWidth(3, 50);   // 数量（缩短）
    ui->tableWidget_ed3_data->setColumnWidth(4, 60);   // 状态（缩短）
    
    // 设置状态栏
    statusBar()->showMessage("就绪");

    // 添加PLC TCP连接状态标签到状态栏
    QLabel *tcpStatusLabel = new QLabel("PLC连接: 未连接");
    tcpStatusLabel->setObjectName("tcpStatusLabel");
    tcpStatusLabel->setStyleSheet("QLabel { color: red; font-weight: bold; padding: 2px 8px; }");
    statusBar()->addPermanentWidget(tcpStatusLabel);
    
    // 添加服务端TCP连接状态标签到状态栏
    QLabel *serverTcpStatusLabel = new QLabel("服务端连接: 未连接");
    serverTcpStatusLabel->setObjectName("serverTcpStatusLabel");
    serverTcpStatusLabel->setStyleSheet("QLabel { color: red; font-weight: bold; padding: 2px 8px; }");
    statusBar()->addPermanentWidget(serverTcpStatusLabel);
    
    // 初始化连接状态
    updateConnectionStatus();
    updateServerConnectionStatus();
    
    // 设置库区管理图例标签的富文本格式
    ui->label_warehouse_legend->setTextFormat(Qt::RichText);
    ui->label_warehouse_legend->setText("图例：<span style=\"background-color: #ffd93d; padding: 2px 6px;\">黄色</span> 代表超过最大在库，<span style=\"background-color: #ff6b6b; color: white; padding: 2px 6px;\">红色</span> 代表少于最小在库或少于警戒在库");
    
    // 初始化总装引取班次切换按钮（已隐藏，不再使用）
    ui->pushButton_pickup_shift_toggle->setVisible(false);  // 隐藏按钮
    // ui->pushButton_pickup_shift_toggle->setText("白班");
    // ui->pushButton_pickup_shift_toggle->setChecked(true);
    
    // 设置定时器，每分钟检查一次是否需要自动切换班次（已不再使用，统一使用保存的班次时间设置）
    // connect(m_pickupShiftTimer, &QTimer::timeout, this, &MainWindow::autoUpdatePickupShift);
    // m_pickupShiftTimer->start(60000);  // 每分钟检查一次
    
    // 初始化时自动更新班次（已不再使用，统一使用保存的班次时间设置）
    // autoUpdatePickupShift();
    
    // 初始化当前班次
    m_currentShiftIsDayShift = getCurrentShift();
    
    // 设置班次检测定时器，每分钟检查一次班次是否切换
    m_shiftCheckTimer->setInterval(60000);  // 60秒（1分钟）
    connect(m_shiftCheckTimer, &QTimer::timeout, this, &MainWindow::onShiftCheckTimerTimeout);
    m_shiftCheckTimer->start();  // 启动定时器
    qCInfo(logData) << "班次检测定时器已启动，每分钟检查一次班次切换";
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
    connect(ui->ed2LineWidget, &ED2LineWidget::dataExitedWithStatus, this, &MainWindow::onED2DataExitedWithStatus);
    connect(ui->ed2LineWidget, &ED2LineWidget::positionDoubleClicked, this, &MainWindow::onED2PositionDoubleClicked);
    
    // ED3线可视化连接
    connect(ui->ed3LineWidget, &ED2LineWidget::dataExited, this, &MainWindow::onED3DataExited);
    connect(ui->ed3LineWidget, &ED2LineWidget::dataExitedWithStatus, this, &MainWindow::onED3DataExitedWithStatus);
    connect(ui->ed3LineWidget, &ED2LineWidget::positionDoubleClicked, this, &MainWindow::onED3PositionDoubleClicked);
    
    // 车型管理连接
    connect(ui->pushButton_add_model, &QPushButton::clicked, this, &MainWindow::onAddModel);
    connect(ui->pushButton_clear_models, &QPushButton::clicked, this, &MainWindow::onClearModels);
    connect(ui->pushButton_refresh, &QPushButton::clicked, this, &MainWindow::updateModelComboBox);
    connect(ui->pushButton_edit_models, &QPushButton::clicked, this, &MainWindow::onEditModelsClicked);
    connect(ui->tableWidget_models, &QTableWidget::cellChanged, this, &MainWindow::onModelCellChanged);
    connect(m_modelManager, &ModelManager::modelAdded, this, &MainWindow::onModelAdded);
    connect(m_modelManager, &ModelManager::modelRemoved, this, &MainWindow::onModelRemoved);
    connect(m_modelManager, &ModelManager::modelUpdated, this, &MainWindow::onModelUpdated);
    connect(m_modelManager, &ModelManager::modelsCleared, this, &MainWindow::onModelsCleared);
    
    // 库区管理连接 - 连接库区表格编辑信号，实现自动保存（只有在编辑权限开启时才保存）
    connect(ui->tableWidget_warehouse, &QTableWidget::cellChanged, this, [this](int row, int column) {
        // 只有在编辑权限开启时才保存
        if (!m_warehouseEditEnabled) {
            return;
        }
        
        // 可编辑的列：0=车型代码, 1=车型名称, 2=最大在库/托, 3=标准在库/托, 4=最小在库/托, 5=警戒在库/托, 7=ED线, 8=实托盘, 10=空托盘, 11=备用在库/台
        // 注意：在库数量（台）列（列6）和合计列（列9）不可编辑
        if (column == 0 || column == 1 || column == 2 || column == 3 || column == 4 || column == 5 || column == 7 || column == 8 || column == 10 || column == 11) {
            QTableWidgetItem *codeItem = ui->tableWidget_warehouse->item(row, 0);
            QTableWidgetItem *nameItem = ui->tableWidget_warehouse->item(row, 1);
            QTableWidgetItem *maxStockItem = ui->tableWidget_warehouse->item(row, 2);
            QTableWidgetItem *standardStockItem = ui->tableWidget_warehouse->item(row, 3);
            QTableWidgetItem *minStockItem = ui->tableWidget_warehouse->item(row, 4);
            QTableWidgetItem *alertStockItem = ui->tableWidget_warehouse->item(row, 5);
            QTableWidgetItem *quantityItem = ui->tableWidget_warehouse->item(row, 6);
            QTableWidgetItem *edLineItem = ui->tableWidget_warehouse->item(row, 7);
            QTableWidgetItem *fullTrayItem = ui->tableWidget_warehouse->item(row, 8);
            QTableWidgetItem *totalItem = ui->tableWidget_warehouse->item(row, 9);
            QTableWidgetItem *emptyTrayItem = ui->tableWidget_warehouse->item(row, 10);
            QTableWidgetItem *backupStockItem = ui->tableWidget_warehouse->item(row, 11);
            
            if (codeItem && nameItem && maxStockItem && minStockItem && standardStockItem && 
                alertStockItem && quantityItem && edLineItem && fullTrayItem && emptyTrayItem && backupStockItem) {
                WarehouseArea warehouse;
                warehouse.modelCode = codeItem->text();
                warehouse.modelName = nameItem->text();
                warehouse.maxStockPerUnit = maxStockItem->text().toInt();
                warehouse.minStockPerUnit = minStockItem->text().toInt();
                warehouse.standardStockPerUnit = standardStockItem->text().toInt();
                warehouse.alertStockPerUnit = alertStockItem->text().toInt();
                warehouse.quantity = quantityItem->text().toInt();
                warehouse.edLineCount = edLineItem->text().toInt();
                warehouse.fullTrayCount = fullTrayItem->text().toInt();
                warehouse.emptyTrayCount = emptyTrayItem->text().toInt();
                warehouse.backupStockPerUnit = backupStockItem->text().toInt();
                
                // 特殊处理：如果修改的是空托盘列（列10），且车型是31311或31312，需要合并到31310
                if (column == 10 && (warehouse.modelCode == "31311" || warehouse.modelCode == "31312")) {
                    // 获取31310的库区数据
                    QList<WarehouseArea> allWarehouses = m_database->loadWarehouseAreas();
                    WarehouseArea emptyTrayWarehouse;
                    bool foundEmptyTray = false;
                    
                    for (const WarehouseArea &wh : allWarehouses) {
                        if (wh.modelCode == "31310") {
                            emptyTrayWarehouse = wh;
                            foundEmptyTray = true;
                            break;
                        }
                    }
                    
                    if (!foundEmptyTray) {
                        // 如果找不到31310，创建一个新的记录
                        QList<ModelManager::ModelInfo> models = m_modelManager->getAllModels();
                        for (const auto &model : models) {
                            if (model.code == "31310") {
                                emptyTrayWarehouse.modelCode = "31310";
                                emptyTrayWarehouse.modelName = model.name;
                                emptyTrayWarehouse.quantity = 0;
                                emptyTrayWarehouse.fullTrayCount = 0;
                                emptyTrayWarehouse.emptyTrayCount = 0;
                                break;
                            }
                        }
                    }
                    
                    // 计算差值：新值 - 旧值（旧值应该是0，因为显示为0）
                    int oldValue = 0;  // 31311和31312显示的空托盘始终为0
                    int newValue = warehouse.emptyTrayCount;
                    int delta = newValue - oldValue;
                    
                    // 更新31310的空托盘数量
                    emptyTrayWarehouse.emptyTrayCount += delta;
                    
                    // 保存31310的更新
                    if (m_database->saveWarehouseArea(emptyTrayWarehouse)) {
                        qCInfo(logData) << QString("空托盘编辑（合并到31310） - 车型代码:%1, 空托盘变化:%2, 31310空托盘:%3")
                                        .arg(warehouse.modelCode).arg(delta).arg(emptyTrayWarehouse.emptyTrayCount);
                        updateWarehouseTableRow(emptyTrayWarehouse);
                    }
                    
                    // 将31311或31312的空托盘重置为0（显示）
                    warehouse.emptyTrayCount = 0;
                    emptyTrayItem->setText("0");
                }
                
                // 更新合计列（ED线 + 实托盘）
                int totalCount = warehouse.edLineCount + warehouse.fullTrayCount;
                if (totalItem) {
                    totalItem->setText(QString::number(totalCount));
                }
                
                // 更新数量列（由合计列乘以系数）
                int quantityPerTray = 0;
                QList<ModelManager::ModelInfo> models = m_modelManager->getAllModels();
                for (const auto &model : models) {
                    if (model.code == warehouse.modelCode || model.name == warehouse.modelName) {
                        quantityPerTray = model.quantity;
                        break;
                    }
                }
                
                if (quantityPerTray > 0) {
                    // 计算数量 = 合计列 * 绑定的数量
                    int calculatedQuantity = totalCount * quantityPerTray;
                    warehouse.quantity = calculatedQuantity;
                    // 更新数量列的显示
                    quantityItem->setText(QString::number(calculatedQuantity));
                    qCInfo(logData) << QString("合计列变化，自动计算数量 - 车型:%1, 合计:%2, 每托盘数量:%3, 计算后数量:%4")
                                   .arg(warehouse.modelName).arg(totalCount)
                                   .arg(quantityPerTray).arg(calculatedQuantity);
                } else {
                    // 如果找不到绑定的数量，使用原来的数量
                    warehouse.quantity = quantityItem->text().toInt();
                    qCWarning(logData) << QString("未找到车型%1的绑定数量，使用原数量:%2")
                                      .arg(warehouse.modelName).arg(warehouse.quantity);
                }
                
                saveWarehouseAreaToDatabase(warehouse);
                qCInfo(logData) << QString("库区数据已更新 - 车型代码:%1, 数量:%2, ED线:%3, 实托盘:%4, 空托盘:%5, 合计:%6")
                               .arg(warehouse.modelCode).arg(warehouse.quantity)
                               .arg(warehouse.edLineCount).arg(warehouse.fullTrayCount)
                               .arg(warehouse.emptyTrayCount).arg(totalCount);
                
                // 如果修改的是最大在库、标准在库、最小在库、警戒在库、ED线或实托盘列，更新合计列的颜色
                if (column == 2 || column == 3 || column == 4 || column == 5 || column == 7 || column == 8) {
                    updateTotalItemColor(row);
                }
            }
        }
    });
    
    // 回车键添加记录
    // 车型下拉框连接已移除（UI元素已删除）
    
    // TCP通讯连接
    connect(ui->pushButton_connect, &QPushButton::clicked, this, &MainWindow::onConnectToServer);
    connect(ui->pushButton_disconnect, &QPushButton::clicked, this, &MainWindow::onDisconnectFromServer);
    connect(ui->pushButton_connect_server, &QPushButton::clicked, this, &MainWindow::onConnectToServerConnection);
    connect(ui->pushButton_disconnect_server, &QPushButton::clicked, this, &MainWindow::onDisconnectFromServerConnection);
    connect(ui->pushButton_save_tcp_config, &QPushButton::clicked, this, &MainWindow::onSaveTcpConfig);
    connect(ui->pushButton_save_server_config, &QPushButton::clicked, this, &MainWindow::onSaveServerConfig);
    connect(ui->pushButton_save_database_config, &QPushButton::clicked, this, &MainWindow::onSaveDatabaseConfig);
    connect(ui->pushButton_test_database_connection, &QPushButton::clicked, this, &MainWindow::onTestDatabaseConnection);
    connect(ui->pushButton_delete_records, &QPushButton::clicked, this, &MainWindow::onDeleteRecordsBeforeDate);
    connect(ui->pushButton_save_shift_settings, &QPushButton::clicked, this, &MainWindow::onSaveShiftSettings);
    connect(ui->pushButton_edit_warehouse, &QPushButton::clicked, this, &MainWindow::onEditWarehouseClicked);
    connect(ui->pushButton_change_password, &QPushButton::clicked, this, &MainWindow::onChangePasswordClicked);
    connect(ui->pushButton_reset_password, &QPushButton::clicked, this, &MainWindow::onResetPasswordClicked);
    // 总装引取班次切换按钮连接（已隐藏，不再使用）
    // connect(ui->pushButton_pickup_shift_toggle, &QPushButton::toggled, this, &MainWindow::onPickupShiftToggleClicked);
    
    // TCP工作线程信号连接（PLC连接）
    connect(m_tcpWorkerThread, &TcpWorkerThread::connected, this, &MainWindow::onTcpConnected);
    connect(m_tcpWorkerThread, &TcpWorkerThread::disconnected, this, &MainWindow::onTcpDisconnected);
    connect(m_tcpWorkerThread, &TcpWorkerThread::dataReceived, this, &MainWindow::onTcpDataReceived);
    connect(m_tcpWorkerThread, &TcpWorkerThread::errorOccurred, this, &MainWindow::onTcpError);
    connect(m_tcpWorkerThread, &TcpWorkerThread::dataParsed, this, &MainWindow::onTcpDataParsed);
    connect(m_tcpWorkerThread, &TcpWorkerThread::newProtocolDataParsed, this, &MainWindow::onNewProtocolDataParsed);
    connect(m_tcpWorkerThread, &TcpWorkerThread::connectionStatusReceived, this, &MainWindow::onConnectionStatusReceived);
    
    // 服务端TCP工作线程信号连接
    connect(m_serverTcpWorkerThread, &TcpWorkerThread::connected, this, &MainWindow::onServerTcpConnected);
    connect(m_serverTcpWorkerThread, &TcpWorkerThread::disconnected, this, &MainWindow::onServerTcpDisconnected);
    connect(m_serverTcpWorkerThread, &TcpWorkerThread::dataReceived, this, &MainWindow::onServerTcpDataReceived);
    connect(m_serverTcpWorkerThread, &TcpWorkerThread::errorOccurred, this, &MainWindow::onServerTcpError);
    connect(m_serverTcpWorkerThread, &TcpWorkerThread::connectionStatusReceived, this, &MainWindow::onServerConnectionStatusReceived);
    
    // 启动TCP工作线程
    m_tcpWorkerThread->start();
    qCInfo(logData) << "PLC TCP工作线程已启动";
    
    // 启动服务端TCP工作线程（JSON文本协议，不走78字节PLC解析）
    m_serverTcpWorkerThread->setProtocolMode(TcpClient::ProtocolMode::JsonText);
    m_serverTcpWorkerThread->start();
    qCInfo(logData) << "服务端TCP工作线程已启动";
    
    // 定时上报定时器设置
    m_reportTimer->setInterval(1000);  // 1秒间隔
    connect(m_reportTimer, &QTimer::timeout, this, &MainWindow::onReportTimerTimeout);
    qCInfo(logData) << "定时上报定时器已初始化";
    
    // 服务端心跳包定时器设置
    m_serverHeartbeatTimer->setInterval(30000);  // 30秒发送一次
    m_serverHeartbeatResponseTimer->setSingleShot(true);  // 响应超时单次触发
    connect(m_serverHeartbeatTimer, &QTimer::timeout, this, &MainWindow::onServerHeartbeatTimerTimeout);
    connect(m_serverHeartbeatResponseTimer, &QTimer::timeout, this, &MainWindow::onServerHeartbeatResponseTimerTimeout);
    
    // AGT指令TCP服务端设置
    connect(m_agtTcpServer, &QTcpServer::newConnection, this, &MainWindow::onAgtTcpServerNewConnection);
    startAgtTcpServer();  // 启动TCP服务端
    
    // 库区管理标签页切换事件
    connect(ui->tabWidget, &QTabWidget::currentChanged, this, &MainWindow::onTabChanged);
    
    // 汇总统计筛选连接
    connect(ui->pushButton_summary_search, &QPushButton::clicked, this, &MainWindow::onSummarySearchClicked);
    connect(ui->pushButton_summary_filter_clear, &QPushButton::clicked, this, &MainWindow::onSummaryFilterCleared);
    
    // 历史记录搜索连接
    connect(ui->pushButton_history_search, &QPushButton::clicked, this, &MainWindow::onHistorySearchClicked);
    
    // BACKUP复选框连接 - 控制车型下拉框的启用状态
    connect(ui->checkBox_assembly_backup, &QCheckBox::toggled, this, [this](bool checked) {
        ui->comboBox_assembly_model->setEnabled(checked);
        ui->label_assembly_model->setEnabled(checked);
    });
}

void MainWindow::setupTable()
{
    // 设置数据记录表格属性
    ui->tableWidget_data->setAlternatingRowColors(true);
    ui->tableWidget_data->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableWidget_data->setSortingEnabled(false);  // 禁用自动排序，只使用筛选功能
    
    // 设置ED2数据记录表头
    QStringList headers;
    headers << "记录时间" << "车型代码" << "车型名称" << "数量" << "状态";
    ui->tableWidget_data->setHorizontalHeaderLabels(headers);
    
    // 设置ED3数据记录表格属性
    ui->tableWidget_ed3_data->setAlternatingRowColors(true);
    ui->tableWidget_ed3_data->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableWidget_ed3_data->setSortingEnabled(false);  // 禁用自动排序，只使用筛选功能
    
    // 设置ED3数据记录表头
    QStringList ed3Headers;
    ed3Headers << "记录时间" << "车型代码" << "车型名称" << "数量" << "状态";
    ui->tableWidget_ed3_data->setHorizontalHeaderLabels(ed3Headers);
    
    // 设置车型管理表格属性
    ui->tableWidget_models->setAlternatingRowColors(true);
    ui->tableWidget_models->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableWidget_models->setSortingEnabled(false);  // 禁用排序，使用筛选功能
    ui->tableWidget_models->setEditTriggers(QAbstractItemView::NoEditTriggers);  // 只读，车型由服务端同步
    
    ui->tableWidget_models->setColumnCount(4);
    // 设置车型管理表头
    QStringList modelHeaders;
    modelHeaders << "装配编号" << "车型代码" << "车型名称" << "数量";
    ui->tableWidget_models->setHorizontalHeaderLabels(modelHeaders);
    ui->tableWidget_models->setColumnWidth(0, 120);  // 装配编号
    ui->tableWidget_models->setColumnWidth(1, 120);  // 车型代码
    ui->tableWidget_models->setColumnWidth(2, 200);  // 车型名称
    ui->tableWidget_models->setColumnWidth(3, 80);   // 数量
    
    // 车型管理：仅显示列表，隐藏手动添加/删除/刷新/修改
    ui->groupBox_add_model->setVisible(false);
    ui->pushButton_clear_models->setVisible(false);
    ui->pushButton_refresh->setVisible(false);
    ui->pushButton_edit_models->setVisible(false);
    
    // 设置库区管理表格属性
    ui->tableWidget_warehouse->setAlternatingRowColors(true);
    ui->tableWidget_warehouse->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableWidget_warehouse->setSortingEnabled(false);  // 禁用排序，使用筛选功能
    
    // 设置表格列数为12列（确保所有列都能显示）
    ui->tableWidget_warehouse->setColumnCount(12);
    
    // 替换为自定义多级表头（需要在设置标签之前）
    MultiHeaderView *multiHeader = new MultiHeaderView(Qt::Horizontal, ui->tableWidget_warehouse);
    ui->tableWidget_warehouse->setHorizontalHeader(multiHeader);
    
    // 设置表头高度以容纳两级表头
    multiHeader->setFixedHeight(50);
    multiHeader->setSectionsClickable(true);
    
    // 设置库区管理表头
    QStringList warehouseHeaders;
    warehouseHeaders << "车型代码" << "车型名称" << "最大在库/托（4H）" << "标准在库/托（3.5H）" 
                     << "最小在库/托（2.5H）" << "警戒在库/托（0.5H）" << "在库数量（台）" << "ED线" << "实托盘（个）" << "合计" << "空托盘（个）" << "备用在库/台";
    ui->tableWidget_warehouse->setHorizontalHeaderLabels(warehouseHeaders);
    QSettings settings(configFilePath(), QSettings::IniFormat);
    for (auto it = warehouseHeaderKeys.cbegin(); it != warehouseHeaderKeys.cend(); ++it) {
        auto *item = ui->tableWidget_warehouse->horizontalHeaderItem(it.key());
        const QString title = settings.value(it.value()).toString().trimmed();
        if (!title.isEmpty()) {
            item->setText(title);
        }
        // 保存原始标题，避免把筛选标记带入编辑框。
        item->setData(Qt::UserRole, item->text());
        item->setToolTip(item->text() + "\n双击修改标题");
    }
    
    // 设置父级表头：ED线、实托盘、合计（列7、8、9）的父级表头，在库数量（台）列不在其中
    multiHeader->setParentHeader(7, 3, "实际在库/台");
    
    // 设置库区表格列宽
    ui->tableWidget_warehouse->setColumnWidth(0, 150); // 车型代码
    ui->tableWidget_warehouse->setColumnWidth(1, 200); // 车型名称
    ui->tableWidget_warehouse->setColumnWidth(2, 150); // 最大在库/托（4H）
    ui->tableWidget_warehouse->setColumnWidth(3, 150); // 标准在库/托（3.5H）
    ui->tableWidget_warehouse->setColumnWidth(4, 150); // 最小在库/托（2.5H）
    ui->tableWidget_warehouse->setColumnWidth(5, 150); // 警戒在库/托（0.5H）
    ui->tableWidget_warehouse->setColumnWidth(6, 120); // 在库数量（台）
    ui->tableWidget_warehouse->setColumnWidth(7, 100); // ED线
    ui->tableWidget_warehouse->setColumnWidth(8, 120); // 实托盘（个）
    ui->tableWidget_warehouse->setColumnWidth(9, 100); // 合计
    ui->tableWidget_warehouse->setColumnWidth(10, 120); // 空托盘（个）
    ui->tableWidget_warehouse->setColumnWidth(11, 120); // 备用在库/台
    
    // 初始化库区表格为不可编辑
    setWarehouseTableEditable(false);
    
    // 设置ED2统计表格属性
    ui->tableWidget->setAlternatingRowColors(true);
    ui->tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableWidget->setSortingEnabled(false);
    ui->tableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);  // 设置为只读
    
    // 设置ED2统计表格列数为9列
    ui->tableWidget->setColumnCount(9);
    
    // 设置ED2统计表格表头（9列：车型名称、搬出统计、ED线数量、车型名称、搬出统计、ED线数量、车型名称、搬出统计、ED线数量）
    QStringList statisticsHeaders;
    statisticsHeaders << "车型名称" << "搬出统计" << "ED线数量" << "车型名称" << "搬出统计" << "ED线数量" << "车型名称" << "搬出统计" << "ED线数量";
    ui->tableWidget->setHorizontalHeaderLabels(statisticsHeaders);
    
    // 设置ED2统计表格列宽（减小搬出统计和ED线数量列宽度）
    ui->tableWidget->setColumnWidth(0, 120);  // 车型名称
    ui->tableWidget->setColumnWidth(1, 60);   // 搬出统计
    ui->tableWidget->setColumnWidth(2, 60);   // ED线数量
    ui->tableWidget->setColumnWidth(3, 120);  // 车型名称
    ui->tableWidget->setColumnWidth(4, 60);   // 搬出统计
    ui->tableWidget->setColumnWidth(5, 60);   // ED线数量
    ui->tableWidget->setColumnWidth(6, 120);  // 车型名称
    ui->tableWidget->setColumnWidth(7, 60);   // 搬出统计
    ui->tableWidget->setColumnWidth(8, 60);   // ED线数量
    
    // 设置ED3统计表格属性
    ui->tableWidget_2->setAlternatingRowColors(true);
    ui->tableWidget_2->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableWidget_2->setSortingEnabled(false);
    ui->tableWidget_2->setEditTriggers(QAbstractItemView::NoEditTriggers);  // 设置为只读
    
    // 设置ED3统计表格列数为9列
    ui->tableWidget_2->setColumnCount(9);
    
    // 设置ED3统计表格表头（9列：车型名称、搬出统计、ED线数量、车型名称、搬出统计、ED线数量、车型名称、搬出统计、ED线数量）
    QStringList ed3StatisticsHeaders;
    ed3StatisticsHeaders << "车型名称" << "搬出统计" << "ED线数量" << "车型名称" << "搬出统计" << "ED线数量" << "车型名称" << "搬出统计" << "ED线数量";
    ui->tableWidget_2->setHorizontalHeaderLabels(ed3StatisticsHeaders);
    
    // 设置ED3统计表格列宽（减小搬出统计和ED线数量列宽度）
    ui->tableWidget_2->setColumnWidth(0, 120);  // 车型名称
    ui->tableWidget_2->setColumnWidth(1, 60);   // 搬出统计
    ui->tableWidget_2->setColumnWidth(2, 60);   // ED线数量
    ui->tableWidget_2->setColumnWidth(3, 120);  // 车型名称
    ui->tableWidget_2->setColumnWidth(4, 60);   // 搬出统计
    ui->tableWidget_2->setColumnWidth(5, 60);   // ED线数量
    ui->tableWidget_2->setColumnWidth(6, 120);  // 车型名称
    ui->tableWidget_2->setColumnWidth(7, 60);   // 搬出统计
    ui->tableWidget_2->setColumnWidth(8, 60);   // ED线数量
    
    // 设置AGT滑槽记录表格
    setupAgtSlotTable();
    
    // 设置总装记录表格
    setupAssemblyTable();
    
    // 设置历史记录表格属性（禁用排序，只使用筛选功能）
    ui->tableWidget_history_records->setSortingEnabled(false);
    ui->tableWidget_statistics->setSortingEnabled(false);
    
    // 设置删除历史记录和班次时间设置区域各占一半宽度
    ui->horizontalLayout_delete_and_shift->setStretchFactor(ui->groupBox_delete_records, 1);
    ui->horizontalLayout_delete_and_shift->setStretchFactor(ui->groupBox_shift_settings, 1);
    
    // 初始化历史记录时间选择器（默认设置为今天）
    QDateTime now = QDateTime::currentDateTime();
    QDateTime startOfDay = QDateTime(now.date(), QTime(0, 0, 0));
    QDateTime endOfDay = QDateTime(now.date(), QTime(23, 59, 59));
    ui->dateTimeEdit_history_start->setDateTime(startOfDay);
    ui->dateTimeEdit_history_end->setDateTime(endOfDay);
    
    // 初始化汇总统计筛选条件
    m_summaryStartTime = QDateTime();
    m_summaryEndTime = QDateTime();
    m_summaryModelFilter = "";
    m_summarySearchPerformed = false;
    
    // 初始化汇总统计日期时间选择器
    QDateTime yesterday = now.addDays(-1);  // 前一天
    // 开始时间设置为前一天，结束时间设置为当前时间
    ui->dateTimeEdit_summary_start->setDateTime(yesterday);
    ui->dateTimeEdit_summary_end->setDateTime(now);
    
    // 初始化汇总统计车型下拉框
    updateSummaryModelComboBox();
    
    // 初始化总装界面车型下拉框
    updateAssemblyModelComboBox();
    
    // 初始化总装界面车型下拉框状态（默认禁用，因为复选框未选中）
    ui->comboBox_assembly_model->setEnabled(false);
    ui->label_assembly_model->setEnabled(false);
    
    // 初始化总装记录汇总统计（显示0，因为还未执行搜索）
    m_summarySearchPerformed = false;
    updateAssemblySummary();
    
    // 初始化车型下拉框
    updateModelComboBox();
    
    // 初始化ED2统计表格
    updateED2StatisticsTable();
    
    // 初始化ED3统计表格
    updateED3StatisticsTable();
}

void MainWindow::setupTableFilter()
{
    // 连接ED2表格表头点击信号
    connect(ui->tableWidget_data->horizontalHeader(), &QHeaderView::sectionClicked, 
            this, &MainWindow::onTableHeaderClicked);
    
    // 连接ED3表格表头点击信号
    connect(ui->tableWidget_ed3_data->horizontalHeader(), &QHeaderView::sectionClicked, 
            this, &MainWindow::onED3TableHeaderClicked);
    
    // 连接库区管理表格表头点击信号
    connect(ui->tableWidget_warehouse->horizontalHeader(), &QHeaderView::sectionClicked, 
            this, &MainWindow::onWarehouseTableHeaderClicked);
    connect(ui->tableWidget_warehouse->horizontalHeader(), &QHeaderView::sectionDoubleClicked,
            this, &MainWindow::onWarehouseTableHeaderDoubleClicked);
    m_warehouseFilterTimer.setSingleShot(true);
    m_warehouseFilterTimer.setTimerType(Qt::PreciseTimer);
    connect(&m_warehouseFilterTimer, &QTimer::timeout, this, [this]() {
        if (ui->tableWidget_warehouse->isVisible() && !QApplication::activeModalWidget()) {
            showFilterMenu(ui->tableWidget_warehouse, m_pendingWarehouseColumn);
        }
    });
    
    // 连接车型管理表格表头点击信号
    connect(ui->tableWidget_models->horizontalHeader(), &QHeaderView::sectionClicked, 
            this, &MainWindow::onModelsTableHeaderClicked);
    
    // 连接AGT滑槽记录表格表头点击信号（4个表格）
    connect(ui->tableWidget_agt_slot_full_in->horizontalHeader(), &QHeaderView::sectionClicked, 
            this, &MainWindow::onAgtSlotTableHeaderClicked);
    connect(ui->tableWidget_agt_slot_full_out->horizontalHeader(), &QHeaderView::sectionClicked, 
            this, &MainWindow::onAgtSlotTableHeaderClicked);
    connect(ui->tableWidget_agt_slot_empty_in->horizontalHeader(), &QHeaderView::sectionClicked, 
            this, &MainWindow::onAgtSlotTableHeaderClicked);
    connect(ui->tableWidget_agt_slot_empty_out->horizontalHeader(), &QHeaderView::sectionClicked, 
            this, &MainWindow::onAgtSlotTableHeaderClicked);
    
    // 连接总装记录表格表头点击信号
    connect(ui->tableWidget_assembly->horizontalHeader(), &QHeaderView::sectionClicked, 
            this, &MainWindow::onAssemblyTableHeaderClicked);
    
    // 连接历史记录表格表头点击信号
    connect(ui->tableWidget_history_records->horizontalHeader(), &QHeaderView::sectionClicked, 
            this, &MainWindow::onHistoryTableHeaderClicked);
    
    qCInfo(logUI) << "表格筛选功能已初始化";
}

void MainWindow::onTableHeaderClicked(int column)
{
    showFilterMenu(ui->tableWidget_data, column);
}

void MainWindow::onED3TableHeaderClicked(int column)
{
    showFilterMenu(ui->tableWidget_ed3_data, column);
}

void MainWindow::onWarehouseTableHeaderClicked(int column)
{
    m_warehouseFilterTimer.stop();
    if (warehouseHeaderKeys.contains(column)) {
        // 等待双击判定，避免第一次点击就打开筛选菜单。
        m_pendingWarehouseColumn = column;
        m_warehouseFilterTimer.start(QApplication::doubleClickInterval());
        return;
    }
    showFilterMenu(ui->tableWidget_warehouse, column);
}

void MainWindow::onWarehouseTableHeaderDoubleClicked(int column)
{
    m_warehouseFilterTimer.stop();
    if (!warehouseHeaderKeys.contains(column)) {
        return;
    }

    auto *item = ui->tableWidget_warehouse->horizontalHeaderItem(column);
    const QString currentTitle = item->data(Qt::UserRole).toString();
    bool ok = false;
    const QString title = QInputDialog::getText(this, "修改库区表头", "请输入列标题",
                                               QLineEdit::Normal, currentTitle, &ok).trimmed();
    if (!ok || title == currentTitle) {
        return;
    }
    if (title.isEmpty()) {
        QMessageBox::warning(this, "修改库区表头", "标题不能为空。");
        return;
    }

    QSettings settings(configFilePath(), QSettings::IniFormat);
    settings.setValue(warehouseHeaderKeys.value(column), title);
    settings.sync();
    if (settings.status() != QSettings::NoError) {
        QMessageBox::warning(this, "保存失败", "无法保存列标题，请检查 config.ini 的写入权限。");
        return;
    }

    item->setData(Qt::UserRole, title);
    item->setToolTip(title + "\n双击修改标题");
    updateTableHeaderStyle(ui->tableWidget_warehouse);
}

void MainWindow::onModelsTableHeaderClicked(int column)
{
    showFilterMenu(ui->tableWidget_models, column);
}

void MainWindow::onAgtSlotTableHeaderClicked(int column)
{
    // 根据发送信号的表格对象来确定是哪个表格
    QHeaderView *header = qobject_cast<QHeaderView*>(sender());
    if (!header) {
        return;
    }
    
    QTableWidget *table = qobject_cast<QTableWidget*>(header->parent());
    if (table) {
        showFilterMenu(table, column);
    }
}

void MainWindow::onAssemblyTableHeaderClicked(int column)
{
    showFilterMenu(ui->tableWidget_assembly, column);
}

void MainWindow::onHistoryTableHeaderClicked(int column)
{
    showFilterMenu(ui->tableWidget_history_records, column);
}

void MainWindow::showFilterMenu(QTableWidget *table, int column)
{
    // 创建筛选菜单
    QMenu *filterMenu = new QMenu(this);
    
    // 获取该列的所有唯一值
    QStringList uniqueValues = getUniqueColumnValues(table, column);
    
    // 添加"显示全部"选项
    QAction *showAllAction = filterMenu->addAction("显示全部");
    showAllAction->setData(QVariant(""));
    
    // 添加分隔线
    filterMenu->addSeparator();
    
    // 添加每个唯一值作为筛选选项
    for (const QString &value : uniqueValues) {
        if (!value.isEmpty()) {
            QAction *action = filterMenu->addAction(value);
            action->setData(QVariant(value));
            
            // 如果该列已经有筛选条件，标记当前选中的值
            QMap<int, QString> *filters = getFiltersForTable(table);
            if (filters && filters->contains(column) && filters->value(column) == value) {
                action->setCheckable(true);
                action->setChecked(true);
            }
        }
    }
    
    // 显示菜单
    QPoint pos = QCursor::pos();
    QAction *selectedAction = filterMenu->exec(pos);
    
    if (selectedAction) {
        QString filterValue = selectedAction->data().toString();
        QMap<int, QString> *filters = getFiltersForTable(table);
        
        if (filterValue.isEmpty()) {
            // 清除该列的筛选
            filters->remove(column);
            // 重新应用所有剩余的筛选条件
            if (filters->isEmpty()) {
                clearFilter(table);
            } else {
                // 重新应用所有筛选条件
                applyFilter(table, -1, "");  // column参数在这里不重要，因为会应用所有筛选
            }
        } else {
            // 应用筛选
            (*filters)[column] = filterValue;
            // 应用所有筛选条件（包括新添加的）
            applyFilter(table, column, filterValue);
        }
        
        // 更新表头显示（可选：在表头显示筛选图标或标记）
        updateTableHeaderStyle(table);
        
        // 如果是总装记录表格，且已执行搜索，更新汇总统计
        if (table == ui->tableWidget_assembly && m_summarySearchPerformed) {
            updateAssemblySummary();
        }
    }
    
    delete filterMenu;
}

void MainWindow::applyFilter(QTableWidget *table, int column, const QString &filterValue)
{
    // 先清除所有行的隐藏状态
    for (int row = 0; row < table->rowCount(); ++row) {
        table->setRowHidden(row, false);
    }
    
    // 获取所有筛选条件
    QMap<int, QString> *filters = getFiltersForTable(table);
    if (!filters) {
        return;
    }
    
    // 如果没有筛选条件，显示所有行
    if (filters->isEmpty()) {
        qCInfo(logData) << "已清除所有筛选";
        // 如果是总装记录表格，且已执行搜索，更新汇总统计
        if (table == ui->tableWidget_assembly && m_summarySearchPerformed) {
            updateAssemblySummary();
        }
        return;
    }
    
    // 应用所有筛选条件（AND逻辑：所有条件都满足才显示）
    for (int row = 0; row < table->rowCount(); ++row) {
        bool shouldShow = true;
        
        // 检查该行是否满足所有筛选条件
        for (auto it = filters->begin(); it != filters->end(); ++it) {
            int filterColumn = it.key();
            QString filterVal = it.value();
            
            QTableWidgetItem *item = table->item(row, filterColumn);
            if (item) {
                QString cellValue = item->text();
                // 如果是日期时间列，提取日期部分进行比较
                if (isDateTimeColumn(table, filterColumn)) {
                    cellValue = extractDateFromDateTime(cellValue);
                }
                // 如果单元格值不匹配筛选条件，该行不应该显示
                if (cellValue != filterVal) {
                    shouldShow = false;
                    break;
                }
            } else {
                // 如果单元格为空，且筛选值不为空，则不显示
                if (!filterVal.isEmpty()) {
                    shouldShow = false;
                    break;
                }
            }
        }
        
        // 根据shouldShow决定是否隐藏该行
        table->setRowHidden(row, !shouldShow);
    }
    
    qCInfo(logData) << QString("已应用筛选 - 列%1: %2，共%3个筛选条件").arg(column).arg(filterValue).arg(filters->size());
    
    // 如果是总装记录表格，更新汇总统计
    if (table == ui->tableWidget_assembly) {
        updateAssemblySummary();
    }
}

void MainWindow::clearFilter(QTableWidget *table)
{
    // 显示所有行
    for (int row = 0; row < table->rowCount(); ++row) {
        table->setRowHidden(row, false);
    }
    
    qCInfo(logData) << "已清除所有筛选";
    
    // 如果是总装记录表格，更新汇总统计
    if (table == ui->tableWidget_assembly) {
        updateAssemblySummary();
    }
}

bool MainWindow::isDateTimeColumn(QTableWidget *table, int column)
{
    if (table == ui->tableWidget_warehouse) {
        return false;
    }
    // 获取表头文本
    QTableWidgetItem *headerItem = table->horizontalHeaderItem(column);
    if (!headerItem) {
        return false;
    }
    
    QString headerText = headerItem->text();
    // 检查是否是日期时间相关的列
    return headerText.contains("时间") || headerText.contains("日期");
}

QString MainWindow::extractDateFromDateTime(const QString &dateTimeStr)
{
    // 日期时间格式通常是 "yyyy-MM-dd hh:mm:ss"
    // 提取日期部分（前10个字符）
    if (dateTimeStr.length() >= 10) {
        return dateTimeStr.left(10);  // "yyyy-MM-dd"
    }
    return dateTimeStr;
}

QStringList MainWindow::getUniqueColumnValues(QTableWidget *table, int column)
{
    QSet<QString> uniqueSet;
    bool isDateTime = isDateTimeColumn(table, column);
    
    for (int row = 0; row < table->rowCount(); ++row) {
        QTableWidgetItem *item = table->item(row, column);
        if (item && !item->text().isEmpty()) {
            QString value = item->text();
            // 如果是日期时间列，提取日期部分
            if (isDateTime) {
                value = extractDateFromDateTime(value);
            }
            uniqueSet.insert(value);
        }
    }
    
    QStringList uniqueList = uniqueSet.values();
    uniqueList.sort();
    return uniqueList;
}

QMap<int, QString>* MainWindow::getFiltersForTable(QTableWidget *table)
{
    if (table == ui->tableWidget_data) {
        return &m_ed2Filters;
    } else if (table == ui->tableWidget_ed3_data) {
        return &m_ed3Filters;
    } else if (table == ui->tableWidget_warehouse) {
        return &m_warehouseFilters;
    } else if (table == ui->tableWidget_models) {
        return &m_modelsFilters;
    } else if (table == ui->tableWidget_agt_slot_full_in) {
        return &m_agtSlotFullInFilters;
    } else if (table == ui->tableWidget_agt_slot_full_out) {
        return &m_agtSlotFullOutFilters;
    } else if (table == ui->tableWidget_agt_slot_empty_in) {
        return &m_agtSlotEmptyInFilters;
    } else if (table == ui->tableWidget_agt_slot_empty_out) {
        return &m_agtSlotEmptyOutFilters;
    } else if (table == ui->tableWidget_assembly) {
        return &m_assemblyFilters;
    } else if (table == ui->tableWidget_history_records) {
        return &m_historyFilters;
    }
    return nullptr;
}

void MainWindow::updateTableHeaderStyle(QTableWidget *table)
{
    QMap<int, QString> *filters = getFiltersForTable(table);
    if (!filters) {
        return;
    }
    
    // 更新表头样式，显示哪些列有筛选
    for (int col = 0; col < table->columnCount(); ++col) {
        QTableWidgetItem *headerItem = table->horizontalHeaderItem(col);
        if (headerItem) {
            if (table == ui->tableWidget_warehouse && warehouseHeaderKeys.contains(col)) {
                const QString title = headerItem->data(Qt::UserRole).toString();
                const bool filtered = filters->contains(col);
                headerItem->setText(filtered ? title + " [筛选]" : title);
                headerItem->setForeground(filtered ? QBrush(QColor("#2196F3")) : QBrush());
                continue;
            }
            QString headerText = headerItem->text();
            if (filters->contains(col)) {
                // 有筛选的列，在表头文本后添加标记
                if (!headerText.endsWith(" [筛选]")) {
                    headerItem->setText(headerText + " [筛选]");
                    headerItem->setForeground(QBrush(QColor("#2196F3")));  // 蓝色标记
                }
            } else {
                // 没有筛选的列，恢复原始文本
                if (headerText.endsWith(" [筛选]")) {
                    headerText.remove(" [筛选]");
                    headerItem->setText(headerText);
                    headerItem->setForeground(QBrush());  // 恢复默认颜色
                }
            }
        }
    }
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
    qCInfo(logData) << "用户请求导出历史记录数据";
    
    // 获取时间范围
    QDateTime startTime = ui->dateTimeEdit_history_start->dateTime();
    QDateTime endTime = ui->dateTimeEdit_history_end->dateTime();
    
    // 验证时间范围
    if (startTime > endTime) {
        QMessageBox::warning(this, "警告", "开始时间不能大于结束时间！");
        return;
    }
    
    // 确定导出类型和默认文件名
    QString exportType;
    QString defaultFileName;
    
    if (ui->radioButton_agt_slot_history->isChecked()) {
        exportType = "AGT滑槽记录";
        defaultFileName = QString("AGT滑槽记录_%1_%2.csv")
                         .arg(startTime.toString("yyyyMMdd_HHmmss"))
                         .arg(endTime.toString("yyyyMMdd_HHmmss"));
    } else if (ui->radioButton_ed_data_history->isChecked()) {
        exportType = "电泳数据记录";
        defaultFileName = QString("电泳数据记录_%1_%2.csv")
                         .arg(startTime.toString("yyyyMMdd_HHmmss"))
                         .arg(endTime.toString("yyyyMMdd_HHmmss"));
    } else if (ui->radioButton_assembly_history->isChecked()) {
        exportType = "总装记录";
        defaultFileName = QString("总装记录_%1_%2.csv")
                         .arg(startTime.toString("yyyyMMdd_HHmmss"))
                         .arg(endTime.toString("yyyyMMdd_HHmmss"));
    } else {
        QMessageBox::warning(this, "警告", "请先选择要导出的历史记录类型！");
        return;
    }
    
    QString filename = QFileDialog::getSaveFileName(this, QString("导出%1").arg(exportType), 
                                                   defaultFileName, 
                                                   "CSV文件 (*.csv)");
    if (!filename.isEmpty()) {
        qCInfo(logData) << QString("开始导出%1到文件: %2").arg(exportType).arg(filename);
        
        // 根据类型导出数据
        if (ui->radioButton_agt_slot_history->isChecked()) {
            exportAgtSlotHistoryToCSV(filename, startTime, endTime);
        } else if (ui->radioButton_ed_data_history->isChecked()) {
            exportTrayHistoryToCSV(filename, startTime, endTime);
        } else if (ui->radioButton_assembly_history->isChecked()) {
            exportAssemblyHistoryToCSV(filename, startTime, endTime);
        }
        
        statusBar()->showMessage(QString("%1已导出到: %2").arg(exportType).arg(filename), 5000);
        qCInfo(logData) << QString("%1导出完成").arg(exportType);
    } else {
        qCInfo(logData) << "用户取消导出操作";
    }
}

void MainWindow::onExit()
{
    close();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    // 弹出密码输入框
    bool ok;
    QString password = QInputDialog::getText(
        this,
        "密码验证",
        "请输入密码以关闭软件：",
        QLineEdit::Password,
        "",
        &ok
    );
    
    if (!ok) {
        // 用户取消输入，阻止关闭
        qCInfo(logData) << "用户取消密码输入，阻止关闭软件";
        event->ignore();
        return;
    }
    
    // 验证密码
    if (!validateWarehousePassword(password)) {
        // 密码验证失败
        qCWarning(logData) << "关闭软件密码验证失败";
        QMessageBox::warning(this, "错误", "密码错误，无法关闭软件！");
        event->ignore();
        return;
    }
    
    // 密码验证成功，开始清理资源
    qCInfo(logData) << "关闭软件密码验证成功，开始清理资源";
    
    // 先隐藏窗口，让用户感觉软件已经关闭
    hide();
    
    // 停止所有定时器
    if (m_reportTimer && m_reportTimer->isActive()) {
        m_reportTimer->stop();
    }
    if (m_shiftCheckTimer && m_shiftCheckTimer->isActive()) {
        m_shiftCheckTimer->stop();
    }
    if (m_pickupShiftTimer && m_pickupShiftTimer->isActive()) {
        m_pickupShiftTimer->stop();
    }
    
    // 停止定时上报
    stopPeriodicReport();
    
    // 停止AGT指令TCP服务端
    stopAgtTcpServer();
    
    // 停止TCP工作线程（不等待，让它们在后台退出）
    if (m_tcpWorkerThread && m_tcpWorkerThread->isRunning()) {
        qCInfo(logData) << "停止PLC TCP工作线程";
        m_tcpWorkerThread->stopAutoReconnect();
        m_tcpWorkerThread->stop();
        // 不等待，让线程在后台退出，避免阻塞关闭
    }
    
    // 停止服务端TCP工作线程（不等待，让它们在后台退出）
    if (m_serverTcpWorkerThread && m_serverTcpWorkerThread->isRunning()) {
        qCInfo(logData) << "停止服务端TCP工作线程";
        m_serverTcpWorkerThread->stopAutoReconnect();
        m_serverTcpWorkerThread->stop();
        // 不等待，让线程在后台退出，避免阻塞关闭
    }
    
    // 保存数据到数据库
    saveDataToDatabase();
    
    qCInfo(logData) << "资源清理完成，允许关闭窗口";
    
    // 允许关闭
    event->accept();
    
    // 确保应用程序退出
    QApplication::quit();
}

void MainWindow::onRecordAdded(const DataModel::TrayRecord &record)
{
    // 只显示当前班次的记录
    QDateTime shiftStart, shiftEnd;
    getCurrentShiftTimeRange(shiftStart, shiftEnd);
    
    // 如果记录时间不在当前班次范围内，不添加到表格显示
    if (record.recordTime < shiftStart || record.recordTime > shiftEnd) {
        qCDebug(logData) << QString("ED2记录不在当前班次范围内，不显示 - 时间: %1, 班次范围: %2 到 %3")
                        .arg(record.recordTime.toString("yyyy-MM-dd HH:mm:ss"))
                        .arg(shiftStart.toString("yyyy-MM-dd HH:mm:ss"))
                        .arg(shiftEnd.toString("yyyy-MM-dd HH:mm:ss"));
        return;
    }
    
    addTableRow(record);
    updateStatus();
    
    // 只有在非加载数据时才保存到数据库
    if (!m_isLoadingData) {
        saveTrayRecordToDatabase(record);
    }
    
    // 更新ED2统计表格
    updateED2StatisticsTable();
}

void MainWindow::onRecordsCleared()
{
    ui->tableWidget_data->setRowCount(0);
    m_ed2Filters.clear();
    updateTableHeaderStyle(ui->tableWidget_data);
    updateStatus();
    
    // 更新ED2统计表格
    updateED2StatisticsTable();
}

void MainWindow::onRecordCountChanged(int count)
{
    m_totalRecords = count;
    updateStatus();
}

// ED3数据相关槽函数
void MainWindow::onED3RecordAdded(const DataModel::TrayRecord &record)
{
    // 只显示当前班次的记录
    QDateTime shiftStart, shiftEnd;
    getCurrentShiftTimeRange(shiftStart, shiftEnd);
    
    // 如果记录时间不在当前班次范围内，不添加到表格显示
    if (record.recordTime < shiftStart || record.recordTime > shiftEnd) {
        qCDebug(logData) << QString("ED3记录不在当前班次范围内，不显示 - 时间: %1, 班次范围: %2 到 %3")
                        .arg(record.recordTime.toString("yyyy-MM-dd HH:mm:ss"))
                        .arg(shiftStart.toString("yyyy-MM-dd HH:mm:ss"))
                        .arg(shiftEnd.toString("yyyy-MM-dd HH:mm:ss"));
        return;
    }
    
    addED3TableRow(record);
    updateStatus();
    
    // 只有在非加载数据时才保存到数据库
    if (!m_isLoadingData) {
        saveTrayRecordToDatabase(record);
    }
    
    // 更新ED3统计表格
    updateED3StatisticsTable();
}

void MainWindow::onED3RecordsCleared()
{
    ui->tableWidget_ed3_data->setRowCount(0);
    m_ed3Filters.clear();
    updateTableHeaderStyle(ui->tableWidget_ed3_data);
    updateStatus();
    
    // 更新ED3统计表格
    updateED3StatisticsTable();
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
    
    // 更新库区管理数据（取出时增加数量和实托盘）
    // 只有正常取出时才更新库区，异常取出不更新（通过检查保存的退出状态）
    // 注意：saveTrayRecordToDatabase 已经清除了 m_ed3ExitStatus（如果是异常），所以这里需要先保存状态
    QString currentExitStatus = m_ed3ExitStatus;
    if (currentExitStatus != "异常") {
        // 每次取出操作固定为1个托盘
        updateWarehouseOnExit(modelType, 1);
    } else {
        // 异常取出：不对ED线数量有影响（异常状态不计入ED线）
        qCInfo(logData) << QString("ED3线异常取出 - 车型:%1，不对ED线数量有影响").arg(modelType);
        
        // 检查是否有addEmptyTray标志
        // 从保存的映射中获取addEmptyTray标志（在removeDataAtExitWithModelMatch中保存）
        bool addEmptyTray = m_ed3ExitAddEmptyTrayMap.value(modelType, false);
        
        if (addEmptyTray) {
            // 如果有addEmptyTray标志，更新库区的空托盘+1
            qCInfo(logData) << QString("ED3线异常取出（带空托盘+1标志） - 车型:%1，更新库区空托盘+1").arg(modelType);
            updateWarehouseEmptyTrayOnAbnormalExit(modelType);
            // 使用后清除标志
            m_ed3ExitAddEmptyTrayMap.remove(modelType);
        }
    }
    
    // 更新状态栏
    statusBar()->showMessage(QString("ED3线物品取出: %1 - 数量: %2").arg(modelType).arg(quantity));
}

void MainWindow::onED3DataExitedWithStatus(const QString &modelType, const QString &quantity, const QString &status)
{
    qCInfo(logED2) << QString("ED3线数据退出（带状态） - 车型:%1, 数量:%2, 状态:%3").arg(modelType).arg(quantity).arg(status);
    
    // 创建取出记录
    DataModel::TrayRecord exitRecord;
    exitRecord.recordTime = QDateTime::currentDateTime();
    exitRecord.lineName = "ED3生产线";
    exitRecord.position = "出口";
    exitRecord.trayType = "满托盘";
    exitRecord.modelType = modelType;
    exitRecord.operation = "物品取出";
    
    // 在addRecord之前，先将状态保存到映射中，这样addED3TableRow就能立即获取到正确的状态
    // 使用记录的唯一标识（时间+车型+操作）作为key
    QString statusKey = QString("%1|%2|%3")
                       .arg(exitRecord.recordTime.toString("yyyy-MM-dd hh:mm:ss"))
                       .arg(exitRecord.modelType)
                       .arg(exitRecord.operation);
    m_ed3RecordStatusMap[statusKey] = status;
    
    // 同时设置m_ed3ExitStatus，供saveTrayRecordToDatabase使用
    m_ed3ExitStatus = status;
    
    // 添加到ED3数据模型（这会触发onED3RecordAdded -> addED3TableRow -> saveTrayRecordToDatabase）
    // addED3TableRow会从映射中读取状态，saveTrayRecordToDatabase会使用m_ed3ExitStatus来判断状态
    m_dataModelED3->addRecord(exitRecord);
    qCInfo(logData) << QString("已添加ED3取出记录 - 车型: %1, 状态: %2").arg(modelType).arg(status);
    
    // 保存ED3位置数据到数据库
    saveED3PositionDataToDatabase();
    
    // 更新库区管理数据（取出时增加数量和实托盘）
    // 只有正常取出时才更新库区，异常取出和出口车型不匹配不更新
    if (status != "异常" && status != "出口车型不匹配") {
        // 每次取出操作固定为1个托盘
        updateWarehouseOnExit(modelType, 1);
    } else {
        // 异常取出：不对ED线数量有影响（异常状态不计入ED线）
        // 出口车型不匹配：不更新库区
        if (status == "异常") {
            qCInfo(logData) << QString("ED3线异常取出 - 车型:%1，不对ED线数量有影响").arg(modelType);
            
            // 检查是否有addEmptyTray标志
            // 从保存的映射中获取addEmptyTray标志（在removeDataAtExitWithModelMatch中保存）
            bool addEmptyTray = m_ed3ExitAddEmptyTrayMap.value(modelType, false);
            
            if (addEmptyTray) {
                // 如果有addEmptyTray标志，更新库区的空托盘+1
                qCInfo(logData) << QString("ED3线异常取出（带空托盘+1标志） - 车型:%1，更新库区空托盘+1").arg(modelType);
                updateWarehouseEmptyTrayOnAbnormalExit(modelType);
                // 使用后清除标志
                m_ed3ExitAddEmptyTrayMap.remove(modelType);
            }
        }
    }
    
    // 更新状态栏
    QString statusText;
    if (status == "异常") {
        statusText = "异常取出";
    } else if (status == "出口车型不匹配") {
        statusText = "出口车型不匹配";
    } else {
        statusText = "正常取出";
    }
    statusBar()->showMessage(QString("ED3线物品%1: %2 - 数量: %3").arg(statusText).arg(modelType).arg(quantity));
    
    // 更新统计表格（出口时ED线数量减少）
    updateED3StatisticsTable();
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
    
    // 更新库区管理数据（取出时增加数量和实托盘）
    // 只有正常取出时才更新库区，异常取出不更新（通过检查保存的退出状态）
    // 注意：saveTrayRecordToDatabase 已经清除了 m_ed2ExitStatus（如果是异常），所以这里需要先保存状态
    QString currentExitStatus = m_ed2ExitStatus;
    if (currentExitStatus != "异常") {
        // 每次取出操作固定为1个托盘
        updateWarehouseOnExit(modelType, 1);
    } else {
        // 异常取出：不对ED线数量有影响（异常状态不计入ED线）
        qCInfo(logData) << QString("ED2线异常取出 - 车型:%1，不对ED线数量有影响").arg(modelType);
        
        // 检查是否有addEmptyTray标志
        // 从保存的映射中获取addEmptyTray标志（在removeDataAtExitWithModelMatch中保存）
        bool addEmptyTray = m_ed2ExitAddEmptyTrayMap.value(modelType, false);
        
        if (addEmptyTray) {
            // 如果有addEmptyTray标志，更新库区的空托盘+1
            qCInfo(logData) << QString("ED2线异常取出（带空托盘+1标志） - 车型:%1，更新库区空托盘+1").arg(modelType);
            updateWarehouseEmptyTrayOnAbnormalExit(modelType);
            // 使用后清除标志
            m_ed2ExitAddEmptyTrayMap.remove(modelType);
        }
    }
    
    // 更新状态栏
    statusBar()->showMessage(QString("ED2线物品取出: %1 - 数量: %2").arg(modelType).arg(quantity));
    
    // 更新统计表格（出口时ED线数量减少）
    updateED2StatisticsTable();
}

void MainWindow::onED2DataExitedWithStatus(const QString &modelType, const QString &quantity, const QString &status)
{
    qCInfo(logED2) << QString("ED2线数据退出（带状态） - 车型:%1, 数量:%2, 状态:%3").arg(modelType).arg(quantity).arg(status);
    
    // 创建ED2取出记录
    DataModel::TrayRecord exitRecord;
    exitRecord.recordTime = QDateTime::currentDateTime();
    exitRecord.lineName = "ED2生产线";
    exitRecord.position = "出口";
    exitRecord.trayType = "满托盘";
    exitRecord.modelType = modelType;
    exitRecord.operation = "物品取出";
    
    // 在addRecord之前，先将状态保存到映射中，这样addTableRow就能立即获取到正确的状态
    // 使用记录的唯一标识（时间+车型+操作）作为key
    QString statusKey = QString("%1|%2|%3")
                       .arg(exitRecord.recordTime.toString("yyyy-MM-dd hh:mm:ss"))
                       .arg(exitRecord.modelType)
                       .arg(exitRecord.operation);
    m_ed2RecordStatusMap[statusKey] = status;
    
    // 同时设置m_ed2ExitStatus，供saveTrayRecordToDatabase使用
    m_ed2ExitStatus = status;
    
    // 添加到ED2数据模型（这会触发onRecordAdded -> addTableRow -> saveTrayRecordToDatabase）
    // addTableRow会从映射中读取状态，saveTrayRecordToDatabase会使用m_ed2ExitStatus来判断状态
    m_dataModel->addRecord(exitRecord);
    qCInfo(logData) << QString("已添加ED2取出记录 - 车型: %1, 状态: %2").arg(modelType).arg(status);
    
    // 保存位置数据到数据库
    savePositionDataToDatabase();
    
    // 清除m_ed2ExitStatus，避免影响下一个记录
    // 注意：必须在saveTrayRecordToDatabase之后清除，但saveTrayRecordToDatabase在onRecordAdded中调用
    // 由于信号槽是同步的，这里清除不会影响saveTrayRecordToDatabase，因为saveTrayRecordToDatabase已经在调用栈中
    // 但是为了安全，我们在saveTrayRecordToDatabase中也会清除，所以这里可以不清除
    // 实际上，由于状态已经保存到映射中，addTableRow和saveTrayRecordToDatabase都能正确获取状态
    
    // 更新库区管理数据（取出时增加数量和实托盘）
    // 只有正常取出时才更新库区，异常取出不更新
    if (status != "异常") {
        // 每次取出操作固定为1个托盘
        updateWarehouseOnExit(modelType, 1);
    } else {
        // 异常取出：不对ED线数量有影响（异常状态不计入ED线）
        qCInfo(logData) << QString("ED2线异常取出 - 车型:%1，不对ED线数量有影响").arg(modelType);
        
        // 检查是否有addEmptyTray标志
        // 从保存的映射中获取addEmptyTray标志（在removeDataAtExitWithModelMatch中保存）
        bool addEmptyTray = m_ed2ExitAddEmptyTrayMap.value(modelType, false);
        
        if (addEmptyTray) {
            // 如果有addEmptyTray标志，更新库区的空托盘+1
            qCInfo(logData) << QString("ED2线异常取出（带空托盘+1标志） - 车型:%1，更新库区空托盘+1").arg(modelType);
            updateWarehouseEmptyTrayOnAbnormalExit(modelType);
            // 使用后清除标志
            m_ed2ExitAddEmptyTrayMap.remove(modelType);
        }
    }
    
    // 更新状态栏
    QString statusText;
    if (status == "异常") {
        statusText = "异常取出";
    } else if (status == "出口车型不匹配") {
        statusText = "出口车型不匹配";
    } else {
        statusText = "正常取出";
    }
    statusBar()->showMessage(QString("ED2线物品%1: %2 - 数量: %3").arg(statusText).arg(modelType).arg(quantity));
    
    // 更新统计表格（出口时ED线数量减少）
    updateED2StatisticsTable();
}

void MainWindow::addTableRow(const DataModel::TrayRecord &record)
{
    // 插入到表格最前面（第一行）
    int row = 0;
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
    
    // 状态显示逻辑：
    // 1. 如果是进入操作，显示"进入"
    // 2. 如果是取出操作，检查位置数据是否有异常，有异常显示"异常"，否则显示"取出"
    QString status = "";
    
    // 判断操作类型
    bool isExitOperation = record.operation.contains("送出") || record.operation.contains("取出");
    bool isEntryOperation = record.operation.contains("送入") || record.operation.contains("投入");
    
    if (isEntryOperation) {
        // 进入操作：直接显示"进入"
        status = "进入";
    } else if (isExitOperation) {
        // 取出操作：优先从状态映射中获取状态（适用于从数据库加载的记录）
        QString dbStatus = "";
        QString statusKey = QString("%1|%2|%3")
                           .arg(record.recordTime.toString("yyyy-MM-dd hh:mm:ss"))
                           .arg(record.modelType)
                           .arg(record.operation);
        
        // 首先尝试从状态映射中获取状态（加载数据时保存的，或saveTrayRecordToDatabase中更新的）
        if (m_ed2RecordStatusMap.contains(statusKey)) {
            dbStatus = m_ed2RecordStatusMap[statusKey];
        } else {
            // 如果映射中没有，检查是否有保存的状态（运行时状态）
            // 注意：对于新创建的记录，状态映射可能还没有更新（因为saveTrayRecordToDatabase在addTableRow之后调用）
            // 所以必须使用m_ed2ExitStatus来获取状态
            if (!m_ed2ExitStatus.isEmpty()) {
                // 使用保存的状态，并立即更新到映射中，这样后续查询就能找到
                dbStatus = m_ed2ExitStatus;
                m_ed2RecordStatusMap[statusKey] = dbStatus;
            } else {
                // 如果映射和m_ed2ExitStatus都没有，尝试从数据库查询（运行时新增的记录）
                QList<TrayRecord> dbRecords = m_database->loadTrayRecords("ED2");
                for (const TrayRecord &dbRecord : dbRecords) {
                    if (dbRecord.recordTime == record.recordTime 
                        && dbRecord.modelType == record.modelType 
                        && dbRecord.operation == record.operation) {
                        dbStatus = dbRecord.status;
                        // 同时保存到映射中，避免重复查询
                        m_ed2RecordStatusMap[statusKey] = dbStatus;
                        break;
                    }
                }
            }
        }
        
        // 使用找到的状态
        if (!dbStatus.isEmpty() && (dbStatus == "异常" || dbStatus == "取出" || dbStatus == "出口车型不匹配")) {
            status = dbStatus;
        } else {
            // 如果都没有找到，默认显示"取出"
            status = "取出";
        }
    } else {
        // 其他操作：使用操作类型作为状态
        status = record.operation;
    }
    
    QTableWidgetItem *statusItem = new QTableWidgetItem(status);
    // 如果状态为异常或出口车型不匹配，设置为红色背景
    if (status == "异常" || status == "出口车型不匹配") {
        statusItem->setBackground(QColor("#ff6b6b"));
        statusItem->setForeground(QColor("white"));
    }
    // 正常状态不设置背景色，使用默认样式
    ui->tableWidget_data->setItem(row, 4, statusItem);
    
    // 检查筛选条件，如果新行不符合筛选条件则隐藏
    if (!m_ed2Filters.isEmpty()) {
        bool shouldShow = true;
        for (auto it = m_ed2Filters.begin(); it != m_ed2Filters.end(); ++it) {
            int filterColumn = it.key();
            QString filterVal = it.value();
            QTableWidgetItem *item = ui->tableWidget_data->item(row, filterColumn);
            if (item) {
                QString cellValue = item->text();
                // 如果是日期时间列，提取日期部分进行比较
                if (isDateTimeColumn(ui->tableWidget_data, filterColumn)) {
                    cellValue = extractDateFromDateTime(cellValue);
                }
                if (cellValue != filterVal) {
                    shouldShow = false;
                    break;
                }
            } else if (!filterVal.isEmpty()) {
                shouldShow = false;
                break;
            }
        }
        ui->tableWidget_data->setRowHidden(row, !shouldShow);
    }
}

void MainWindow::addED3TableRow(const DataModel::TrayRecord &record)
{
    // 插入到表格最前面（第一行）
    int row = 0;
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
    
    // 状态显示逻辑：
    // 1. 如果是进入操作，显示"进入"
    // 2. 如果是取出操作，检查位置数据是否有异常，有异常显示"异常"，否则显示"取出"
    QString status = "";
    
    // 判断操作类型
    bool isExitOperation = record.operation.contains("送出") || record.operation.contains("取出");
    bool isEntryOperation = record.operation.contains("送入") || record.operation.contains("投入");
    
    if (isEntryOperation) {
        // 进入操作：直接显示"进入"
        status = "进入";
    } else if (isExitOperation) {
        // 取出操作：优先从状态映射中获取状态（适用于从数据库加载的记录）
        QString dbStatus = "";
        QString statusKey = QString("%1|%2|%3")
                           .arg(record.recordTime.toString("yyyy-MM-dd hh:mm:ss"))
                           .arg(record.modelType)
                           .arg(record.operation);
        
        // 首先尝试从状态映射中获取状态（加载数据时保存的，或saveTrayRecordToDatabase中更新的）
        if (m_ed3RecordStatusMap.contains(statusKey)) {
            dbStatus = m_ed3RecordStatusMap[statusKey];
        } else {
            // 如果映射中没有，检查是否有保存的状态（运行时状态）
            // 注意：对于新创建的记录，状态映射可能还没有更新（因为saveTrayRecordToDatabase在addED3TableRow之后调用）
            // 所以必须使用m_ed3ExitStatus来获取状态
            if (!m_ed3ExitStatus.isEmpty()) {
                // 使用保存的状态，并立即更新到映射中，这样后续查询就能找到
                dbStatus = m_ed3ExitStatus;
                m_ed3RecordStatusMap[statusKey] = dbStatus;
            } else {
                // 如果映射和m_ed3ExitStatus都没有，尝试从数据库查询（运行时新增的记录）
                QList<TrayRecord> dbRecords = m_database->loadTrayRecords("ED3");
                for (const TrayRecord &dbRecord : dbRecords) {
                    if (dbRecord.recordTime == record.recordTime 
                        && dbRecord.modelType == record.modelType 
                        && dbRecord.operation == record.operation) {
                        dbStatus = dbRecord.status;
                        // 同时保存到映射中，避免重复查询
                        m_ed3RecordStatusMap[statusKey] = dbStatus;
                        break;
                    }
                }
            }
        }
        
        // 使用找到的状态
        if (!dbStatus.isEmpty() && (dbStatus == "异常" || dbStatus == "取出" || dbStatus == "出口车型不匹配")) {
            status = dbStatus;
        } else {
            // 如果都没有找到，默认显示"取出"
            status = "取出";
        }
    } else {
        // 其他操作：使用操作类型作为状态
        status = record.operation;
    }
    
    QTableWidgetItem *statusItem = new QTableWidgetItem(status);
    // 如果状态为异常或出口车型不匹配，设置为红色背景
    if (status == "异常" || status == "出口车型不匹配") {
        statusItem->setBackground(QColor("#ff6b6b"));
        statusItem->setForeground(QColor("white"));
    }
    ui->tableWidget_ed3_data->setItem(row, 4, statusItem);
    
    // 检查筛选条件，如果新行不符合筛选条件则隐藏
    if (!m_ed3Filters.isEmpty()) {
        bool shouldShow = true;
        for (auto it = m_ed3Filters.begin(); it != m_ed3Filters.end(); ++it) {
            int filterColumn = it.key();
            QString filterVal = it.value();
            QTableWidgetItem *item = ui->tableWidget_ed3_data->item(row, filterColumn);
            if (item) {
                QString cellValue = item->text();
                // 如果是日期时间列，提取日期部分进行比较
                if (isDateTimeColumn(ui->tableWidget_ed3_data, filterColumn)) {
                    cellValue = extractDateFromDateTime(cellValue);
                }
                if (cellValue != filterVal) {
                    shouldShow = false;
                    break;
                }
            } else if (!filterVal.isEmpty()) {
                shouldShow = false;
                break;
            }
        }
        ui->tableWidget_ed3_data->setRowHidden(row, !shouldShow);
    }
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

void MainWindow::exportAgtSlotHistoryToCSV(const QString &filename, const QDateTime &startTime, const QDateTime &endTime)
{
    QFile file(filename);
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::critical(this, "错误", "无法创建文件！");
        return;
    }
    
    // 写入UTF-8 BOM
    QByteArray bom = QByteArray::fromHex("EFBBBF");
    file.write(bom);
    
    // 从数据库加载数据
    QList<AgtSlotRecord> records = m_database->loadAgtSlotRecordsByTimeRange(startTime, endTime);
    
    // 准备CSV内容
    QString csvContent;
    csvContent += "记录时间,滑槽号,车型代码,车型名称,状态\n";
    
    // 添加数据
    for (const AgtSlotRecord &record : records) {
        csvContent += record.recordTime.toString("yyyy-MM-dd HH:mm:ss") + "," +
                     QString::number(record.slotNumber) + "," +
                     record.modelCode + "," +
                     record.modelName + "," +
                     record.status + "\n";
    }
    
    // 写入UTF-8编码的内容
    file.write(csvContent.toUtf8());
    file.close();
    
    qCInfo(logData) << QString("已导出%1条AGT滑槽记录到CSV文件").arg(records.size());
}

void MainWindow::exportTrayHistoryToCSV(const QString &filename, const QDateTime &startTime, const QDateTime &endTime)
{
    QFile file(filename);
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::critical(this, "错误", "无法创建文件！");
        return;
    }
    
    // 写入UTF-8 BOM
    QByteArray bom = QByteArray::fromHex("EFBBBF");
    file.write(bom);
    
    // 从数据库加载数据（ED2和ED3合并）
    QList<TrayRecord> ed2Records = m_database->loadTrayRecordsByTimeRange(startTime, endTime, "ED2");
    QList<TrayRecord> ed3Records = m_database->loadTrayRecordsByTimeRange(startTime, endTime, "ED3");
    
    // 准备CSV内容
    QString csvContent;
    csvContent += "记录时间,产线,位置,车型代码,车型名称,数量,状态\n";
    
    // 添加ED2数据
    for (const TrayRecord &record : ed2Records) {
        csvContent += record.recordTime.toString("yyyy-MM-dd HH:mm:ss") + "," +
                     "ED2" + "," +
                     record.position + "," +
                     record.modelCode + "," +
                     record.modelType + "," +
                     QString::number(record.quantity) + "," +
                     record.status + "\n";
    }
    
    // 添加ED3数据
    for (const TrayRecord &record : ed3Records) {
        csvContent += record.recordTime.toString("yyyy-MM-dd HH:mm:ss") + "," +
                     "ED3" + "," +
                     record.position + "," +
                     record.modelCode + "," +
                     record.modelType + "," +
                     QString::number(record.quantity) + "," +
                     record.status + "\n";
    }
    
    // 写入UTF-8编码的内容
    file.write(csvContent.toUtf8());
    file.close();
    
    qCInfo(logData) << QString("已导出%1条ED2记录和%2条ED3记录到CSV文件").arg(ed2Records.size()).arg(ed3Records.size());
}

void MainWindow::exportAssemblyHistoryToCSV(const QString &filename, const QDateTime &startTime, const QDateTime &endTime)
{
    QFile file(filename);
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::critical(this, "错误", "无法创建文件！");
        return;
    }
    
    // 写入UTF-8 BOM
    QByteArray bom = QByteArray::fromHex("EFBBBF");
    file.write(bom);
    
    // 从数据库加载数据
    QList<AssemblyRecord> records = m_database->loadAssemblyRecordsByTimeRange(startTime, endTime);
    
    // 准备CSV内容
    QString csvContent;
    csvContent += "记录时间,车型代码,车型名称\n";
    
    // 添加数据
    for (const AssemblyRecord &record : records) {
        csvContent += record.recordDateTime.toString("yyyy-MM-dd HH:mm:ss") + "," +
                     record.modelCode + "," +
                     record.modelName + "\n";
    }
    
    // 写入UTF-8编码的内容
    file.write(csvContent.toUtf8());
    file.close();
    
    qCInfo(logData) << QString("已导出%1条总装记录到CSV文件").arg(records.size());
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
    
    // 统一使用浅绿色背景，黑色字体
    QString defaultColor = "#D0FFD0";  // 浅绿色
    if (m_modelManager->addModel(code, name, quantity, defaultColor)) {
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
        if (item->column() == 1) { // 车型代码列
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

void MainWindow::onEditModelsClicked()
{
    // 弹出密码输入框
    bool ok;
    QString password = QInputDialog::getText(
        this,
        "密码验证",
        "请输入密码以启用车型修改：",
        QLineEdit::Password,
        "",
        &ok
    );
    
    if (!ok) {
        // 用户取消输入
        qCInfo(logData) << "用户取消密码输入";
        return;
    }
    
    // 验证密码（使用库区管理的密码验证逻辑）
    if (validateWarehousePassword(password)) {
        // 密码验证成功，启用编辑模式
        m_modelEditEnabled = true;
        ui->tableWidget_models->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::SelectedClicked);
        qCInfo(logData) << "密码验证成功，车型管理表格已启用编辑模式";
        QMessageBox::information(this, "成功", "密码验证成功，现在可以修改车型了！");
    } else {
        // 密码验证失败
        qCWarning(logData) << "密码验证失败";
        QMessageBox::warning(this, "错误", "密码错误，无法启用车型修改！");
    }
}

void MainWindow::onModelCellChanged(int row, int column)
{
    // 只有在编辑模式下才处理
    if (!m_modelEditEnabled) {
        return;
    }
    
    QTableWidgetItem *item = ui->tableWidget_models->item(row, column);
    if (!item) {
        return;
    }
    
    // 获取车型代码（第1列）
    QTableWidgetItem *codeItem = ui->tableWidget_models->item(row, 1);
    if (!codeItem) {
        return;
    }
    
    QString modelCode = codeItem->text().trimmed();
    if (modelCode.isEmpty()) {
        return;
    }
    
    // 获取原始车型信息
    ModelManager::ModelInfo oldModel = m_modelManager->getModelInfo(modelCode);
    if (oldModel.code.isEmpty()) {
        qCWarning(logData) << QString("未找到车型代码:%1的信息").arg(modelCode);
        return;
    }
    
    QString oldName = oldModel.name;
    int oldQuantity = oldModel.quantity;
    
    // 获取新的值
    QString newName = oldName;
    int newQuantity = oldQuantity;
    
    if (column == 2) {
        // 车型名称列
        newName = item->text().trimmed();
        if (newName.isEmpty()) {
            QMessageBox::warning(this, "警告", "车型名称不能为空！");
            item->setText(oldName);
            return;
        }
    } else if (column == 3) {
        // 数量列
        bool ok;
        newQuantity = item->text().toInt(&ok);
        if (!ok || newQuantity < 1) {
            QMessageBox::warning(this, "警告", "数量必须是大于0的整数！");
            item->setText(QString::number(oldQuantity));
            return;
        }
    } else if (column == 0 || column == 1) {
        // 装配编号、车型代码列不允许修改
        if (column == 0) {
            item->setText(oldModel.assemblyNumber);
        } else {
            item->setText(modelCode);
        }
        return;
    }
    
    // 如果值没有变化，不处理
    if (newName == oldName && newQuantity == oldQuantity) {
        return;
    }
    
    qCInfo(logData) << QString("车型表格单元格变化 - 行:%1, 列:%2, 代码:%3, 旧名称:%4, 新名称:%5, 旧数量:%6, 新数量:%7")
                    .arg(row).arg(column).arg(modelCode).arg(oldName).arg(newName).arg(oldQuantity).arg(newQuantity);
    
    // 更新ModelManager
    ModelManager::ModelInfo updatedModel;
    updatedModel.code = modelCode;
    updatedModel.name = newName;
    updatedModel.quantity = newQuantity;
    updatedModel.color = oldModel.color;
    updatedModel.assemblyNumber = oldModel.assemblyNumber;
    
    if (m_modelManager->updateModel(modelCode, updatedModel)) {
        // 保存到数据库
        saveModelInfoToDatabase(updatedModel);
        
        // 更新所有相关界面
        updateAllInterfacesForModelChange(oldName, newName, modelCode, oldQuantity, newQuantity);
        
        qCInfo(logData) << QString("车型已更新 - 代码:%1, 名称:%2->%3, 数量:%4->%5")
                        .arg(modelCode).arg(oldName).arg(newName).arg(oldQuantity).arg(newQuantity);
    } else {
        qCWarning(logData) << "车型更新失败";
        QMessageBox::warning(this, "错误", "车型更新失败！");
        // 恢复原值
        if (column == 2) {
            item->setText(oldName);
        } else if (column == 3) {
            item->setText(QString::number(oldQuantity));
        }
    }
}

void MainWindow::updateAllInterfacesForModelChange(const QString &oldName, const QString &newName, 
                                                   const QString &modelCode, int oldQuantity, int newQuantity)
{
    // 1. 更新库区管理界面（onModelUpdated已经处理了，但我们需要确保更新）
    for (int i = 0; i < ui->tableWidget_warehouse->rowCount(); ++i) {
        QTableWidgetItem *codeItem = ui->tableWidget_warehouse->item(i, 0);
        if (codeItem && codeItem->text() == modelCode) {
            QTableWidgetItem *nameItem = ui->tableWidget_warehouse->item(i, 1);
            if (nameItem) {
                nameItem->setText(newName);
                
                // 更新数据库
                WarehouseArea warehouse;
                warehouse.modelCode = modelCode;
                warehouse.modelName = newName;
                QTableWidgetItem *maxStockItem = ui->tableWidget_warehouse->item(i, 2);
                QTableWidgetItem *standardStockItem = ui->tableWidget_warehouse->item(i, 3);
                QTableWidgetItem *minStockItem = ui->tableWidget_warehouse->item(i, 4);
                QTableWidgetItem *quantityItem = ui->tableWidget_warehouse->item(i, 6);
                QTableWidgetItem *fullTrayItem = ui->tableWidget_warehouse->item(i, 8);
                QTableWidgetItem *emptyTrayItem = ui->tableWidget_warehouse->item(i, 10);
                QTableWidgetItem *backupStockItem = ui->tableWidget_warehouse->item(i, 11);
                warehouse.maxStockPerUnit = maxStockItem ? maxStockItem->text().toInt() : 0;
                warehouse.standardStockPerUnit = standardStockItem ? standardStockItem->text().toInt() : 0;
                warehouse.minStockPerUnit = minStockItem ? minStockItem->text().toInt() : 0;
                warehouse.quantity = quantityItem ? quantityItem->text().toInt() : 0;
                warehouse.fullTrayCount = fullTrayItem ? fullTrayItem->text().toInt() : 0;
                warehouse.emptyTrayCount = emptyTrayItem ? emptyTrayItem->text().toInt() : 0;
                warehouse.backupStockPerUnit = backupStockItem ? backupStockItem->text().toInt() : 0;
                saveWarehouseAreaToDatabase(warehouse);
            }
            break;
        }
    }
    
    // 2. 更新ED2可视化界面 - 更新所有使用该车型的位置
    QList<PositionData> ed2Positions = m_database->loadPositionData("ED2");
    for (const PositionData &pos : ed2Positions) {
        if (pos.modelType == oldName) {
            // 获取新车型信息
            ModelManager::ModelInfo newModelInfo = m_modelManager->getModelInfo(modelCode);
            if (!newModelInfo.code.isEmpty()) {
                ui->ed2LineWidget->updatePositionData(pos.position, newName, newModelInfo.quantity, newModelInfo.color, pos.status, pos.addEmptyTray);
                
                // 更新数据库
                PositionData updatedData = pos;
                updatedData.modelType = newName;
                updatedData.quantity = newModelInfo.quantity;
                updatedData.color = newModelInfo.color;
                m_database->savePositionData(updatedData, pos.position, "ED2");
            }
        }
    }
    
    // 3. 更新ED3可视化界面 - 更新所有使用该车型的位置
    QList<PositionData> ed3Positions = m_database->loadPositionData("ED3");
    for (const PositionData &pos : ed3Positions) {
        if (pos.modelType == oldName) {
            // 获取新车型信息
            ModelManager::ModelInfo newModelInfo = m_modelManager->getModelInfo(modelCode);
            if (!newModelInfo.code.isEmpty()) {
                ui->ed3LineWidget->updatePositionData(pos.position, newName, newModelInfo.quantity, newModelInfo.color, pos.status, pos.addEmptyTray);
                
                // 更新数据库
                PositionData updatedData = pos;
                updatedData.modelType = newName;
                updatedData.quantity = newModelInfo.quantity;
                updatedData.color = newModelInfo.color;
                m_database->savePositionData(updatedData, pos.position, "ED3");
            }
        }
    }
    
    // 4. 更新统计表格（实时统计，需要更新）
    updateED2StatisticsTable();
    updateED3StatisticsTable();
    
    // 5. 更新总装引取表格（实时统计，需要更新）
    updateAssemblyPickupTable();
    
    // 6. 更新总装界面车型下拉框（实时选项，需要更新）
    updateAssemblyModelComboBox();
    
    // 7. 更新汇总统计车型下拉框（实时选项，需要更新）
    updateSummaryModelComboBox();
    
    // 注意：不修改历史记录表格（ED2数据记录、ED3数据记录、总装记录、AGT滑槽记录）
    // 这些表格保存的是历史数据，应该保持原样
    
    qCInfo(logData) << QString("所有界面已更新 - 车型名称:%1->%2").arg(oldName).arg(newName);
}

void MainWindow::updateTableModelNames(QTableWidget *table, const QString &oldName, const QString &newName, const QString &modelCode)
{
    if (!table) {
        return;
    }
    
    // 查找车型名称列（通常是第2列）
    int modelNameColumn = -1;
    for (int col = 0; col < table->columnCount(); col++) {
        QTableWidgetItem *headerItem = table->horizontalHeaderItem(col);
        if (headerItem && (headerItem->text() == "车型名称" || headerItem->text().contains("车型"))) {
            modelNameColumn = col;
            break;
        }
    }
    
    if (modelNameColumn == -1) {
        // 如果找不到，尝试第2列（常见位置）
        if (table->columnCount() > 2) {
            modelNameColumn = 2;
        } else {
            return;
        }
    }
    
    // 更新所有匹配的车型名称
    for (int row = 0; row < table->rowCount(); row++) {
        QTableWidgetItem *item = table->item(row, modelNameColumn);
        if (item && item->text() == oldName) {
            item->setText(newName);
            
            // 如果表格有车型代码列，也更新它
            if (table->columnCount() > 1) {
                QTableWidgetItem *codeItem = table->item(row, 1);
                if (codeItem) {
                    codeItem->setText(modelCode);
                }
            }
        }
    }
}

void MainWindow::onModelAdded(const ModelManager::ModelInfo &model)
{
    qCInfo(logData) << QString("车型已添加 - 代码:%1, 名称:%2").arg(model.code).arg(model.name);
    updateModelComboBox();
    updateAssemblyModelComboBox();
    
    // 只有在非加载数据时才添加到表格和保存到数据库
    if (!m_isLoadingData) {
        addModelTableRow(model);
        saveModelInfoToDatabase(model);
        
                // 同时添加到库存区
        WarehouseArea warehouse;
        warehouse.modelCode = model.code;
        warehouse.modelName = model.name;
        warehouse.maxStockPerUnit = 0;
        warehouse.minStockPerUnit = 0;
        warehouse.standardStockPerUnit = 0;
        warehouse.quantity = 0;
        warehouse.fullTrayCount = 0;
        warehouse.emptyTrayCount = 0;
        warehouse.backupStockPerUnit = 0;
        
        addWarehouseTableRow(warehouse);
        saveWarehouseAreaToDatabase(warehouse);
        qCInfo(logData) << QString("车型已添加到库存区 - 代码:%1, 名称:%2").arg(model.code).arg(model.name);
        
        // 只有在非加载数据时才更新统计表格（避免启动时频繁更新）
        // 更新ED2统计表格
        updateED2StatisticsTable();
        
        // 更新ED3统计表格
        updateED3StatisticsTable();
    }
    // 加载数据时不更新统计表格，等所有数据加载完成后再统一更新
}

void MainWindow::onModelRemoved(const QString &code)
{
    qCInfo(logData) << QString("车型已移除 - 代码:%1").arg(code);
    updateModelComboBox();
    updateAssemblyModelComboBox();
    removeModelTableRow(code);
    
    // 同时从库存区删除
    removeWarehouseTableRow(code);
    
    // 更新ED2统计表格
    updateED2StatisticsTable();
    
    // 更新ED3统计表格
    updateED3StatisticsTable();
    
    m_database->deleteWarehouseArea(code);
    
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
    updateModelComboBox();
    updateAssemblyModelComboBox();
    saveModelInfoToDatabase(model);
    
    // 同时更新库存区的车型名称
    for (int i = 0; i < ui->tableWidget_warehouse->rowCount(); ++i) {
        QTableWidgetItem *codeItem = ui->tableWidget_warehouse->item(i, 0);
        if (codeItem && codeItem->text() == model.code) {
            QTableWidgetItem *nameItem = ui->tableWidget_warehouse->item(i, 1);
            if (nameItem) {
                nameItem->setText(model.name);
                
                // 更新数据库
                WarehouseArea warehouse;
                warehouse.modelCode = model.code;
                warehouse.modelName = model.name;
                QTableWidgetItem *maxStockItem = ui->tableWidget_warehouse->item(i, 2);
                QTableWidgetItem *standardStockItem = ui->tableWidget_warehouse->item(i, 3);
                QTableWidgetItem *minStockItem = ui->tableWidget_warehouse->item(i, 4);
                QTableWidgetItem *quantityItem = ui->tableWidget_warehouse->item(i, 6);
                QTableWidgetItem *fullTrayItem = ui->tableWidget_warehouse->item(i, 8);
                QTableWidgetItem *emptyTrayItem = ui->tableWidget_warehouse->item(i, 10);
                QTableWidgetItem *backupStockItem = ui->tableWidget_warehouse->item(i, 11);
                warehouse.maxStockPerUnit = maxStockItem ? maxStockItem->text().toInt() : 0;
                warehouse.standardStockPerUnit = standardStockItem ? standardStockItem->text().toInt() : 0;
                warehouse.minStockPerUnit = minStockItem ? minStockItem->text().toInt() : 0;
                warehouse.quantity = quantityItem ? quantityItem->text().toInt() : 0;
                warehouse.fullTrayCount = fullTrayItem ? fullTrayItem->text().toInt() : 0;
                warehouse.emptyTrayCount = emptyTrayItem ? emptyTrayItem->text().toInt() : 0;
                warehouse.backupStockPerUnit = backupStockItem ? backupStockItem->text().toInt() : 0;
                saveWarehouseAreaToDatabase(warehouse);
            }
            break;
        }
    }
}

void MainWindow::onModelsCleared()
{
    qCInfo(logData) << "所有车型已清空";
    // ui->comboBox_model->clear(); // UI元素已删除
    ui->tableWidget_models->setRowCount(0);
    updateAssemblyModelComboBox();
}

void MainWindow::addModelTableRow(const ModelManager::ModelInfo &model)
{
    int row = ui->tableWidget_models->rowCount();
    ui->tableWidget_models->insertRow(row);
    
    // 装配编号
    ui->tableWidget_models->setItem(row, 0, new QTableWidgetItem(model.assemblyNumber));
    
    // 车型代码
    ui->tableWidget_models->setItem(row, 1, new QTableWidgetItem(model.code));
    
    // 车型名称
    ui->tableWidget_models->setItem(row, 2, new QTableWidgetItem(model.name));
    
    // 数量
    ui->tableWidget_models->setItem(row, 3, new QTableWidgetItem(QString::number(model.quantity)));
    
    // 颜色列已移除，所有车型默认使用浅绿色
    
    // 检查筛选条件，如果新行不符合筛选条件则隐藏
    QMap<int, QString> *filters = getFiltersForTable(ui->tableWidget_models);
    if (filters && !filters->isEmpty()) {
        bool shouldShow = true;
        for (auto it = filters->begin(); it != filters->end(); ++it) {
            int filterColumn = it.key();
            QString filterVal = it.value();
            QTableWidgetItem *item = ui->tableWidget_models->item(row, filterColumn);
            if (item) {
                QString cellValue = item->text();
                // 如果是日期时间列，提取日期部分进行比较
                if (isDateTimeColumn(ui->tableWidget_models, filterColumn)) {
                    cellValue = extractDateFromDateTime(cellValue);
                }
                if (cellValue != filterVal) {
                    shouldShow = false;
                    break;
                }
            } else {
                if (!filterVal.isEmpty()) {
                    shouldShow = false;
                    break;
                }
            }
        }
        ui->tableWidget_models->setRowHidden(row, !shouldShow);
    }
}

void MainWindow::removeModelTableRow(const QString &code)
{
    for (int i = 0; i < ui->tableWidget_models->rowCount(); ++i) {
        QTableWidgetItem *item = ui->tableWidget_models->item(i, 1);
        if (item && item->text() == code) {
            ui->tableWidget_models->removeRow(i);
            break;
        }
    }
}

void MainWindow::updateModelTableRow(const ModelManager::ModelInfo &model)
{
    for (int i = 0; i < ui->tableWidget_models->rowCount(); ++i) {
        QTableWidgetItem *item = ui->tableWidget_models->item(i, 1);
        if (item && item->text() == model.code) {
            ui->tableWidget_models->setItem(i, 0, new QTableWidgetItem(model.assemblyNumber));
            ui->tableWidget_models->setItem(i, 2, new QTableWidgetItem(model.name));
            ui->tableWidget_models->setItem(i, 3, new QTableWidgetItem(QString::number(model.quantity)));
            
            // 颜色列已移除，所有车型默认使用浅绿色
            break;
        }
    }
}

void MainWindow::updateED2StatisticsTable()
{
    // 获取所有车型
    QList<ModelManager::ModelInfo> allModels = m_modelManager->getAllModels();
    
    // 获取当前班次的时间范围（使用保存的班次时间设置）
    QDateTime startTime, endTime;
    getCurrentShiftTimeRange(startTime, endTime);
    
    // 判断是早班还是晚班（用于日志显示）
    bool isDayShift = false;
    QString dayShiftStartStr = m_database->loadSystemConfig("day_shift_start", "07:15");
    QString dayShiftEndStr = m_database->loadSystemConfig("day_shift_end", "17:30");
    QTime dayShiftStart = QTime::fromString(dayShiftStartStr, "HH:mm");
    QTime dayShiftEnd = QTime::fromString(dayShiftEndStr, "HH:mm");
    if (!dayShiftStart.isValid()) dayShiftStart = QTime(7, 15);
    if (!dayShiftEnd.isValid()) dayShiftEnd = QTime(17, 30);
    
    QDateTime now = QDateTime::currentDateTime();
    QTime currentTime = now.time();
    if (dayShiftEnd >= dayShiftStart) {
        // 早班不跨天
        isDayShift = (currentTime >= dayShiftStart && currentTime < dayShiftEnd);
    } else {
        // 早班跨天（理论上不应该，但处理一下）
        isDayShift = !(currentTime >= dayShiftEnd && currentTime < dayShiftStart);
    }
    
    qCInfo(logData) << QString("ED2统计表格更新 - %1，时间范围: %2 到 %3")
                    .arg(isDayShift ? "早班" : "晚班")
                    .arg(startTime.toString("yyyy-MM-dd HH:mm:ss"))
                    .arg(endTime.toString("yyyy-MM-dd HH:mm:ss"));
    
    // 获取所有ED2数据记录
    QList<DataModel::TrayRecord> allRecords = m_dataModel->getAllRecords();
    
    // 统计每个车型的托数
    // 只统计正常取出的记录，正常取出+1
    QMap<QString, int> modelTrayCount;  // 车型名称 -> 托数
    
    // 初始化所有车型的托数为0
    for (const ModelManager::ModelInfo &model : allModels) {
        modelTrayCount[model.name] = 0;
    }
    
    // 遍历所有记录，统计托数
    for (const DataModel::TrayRecord &record : allRecords) {
        // 只统计ED2生产线的记录
        if (record.lineName != "ED2生产线") {
            continue;
        }
        
        // 只统计"物品取出"操作的记录
        if (!record.operation.contains("取出")) {
            continue;
        }
        
        // 检查记录时间是否在时间范围内
        if (record.recordTime < startTime || record.recordTime > endTime) {
            continue;
        }
        
        // 检查记录状态是否为"正常取出"
        // 使用记录的唯一标识（时间+车型+操作）作为key查找状态
        QString statusKey = QString("%1|%2|%3")
                           .arg(record.recordTime.toString("yyyy-MM-dd hh:mm:ss"))
                           .arg(record.modelType)
                           .arg(record.operation);
        
        QString status = m_ed2RecordStatusMap.value(statusKey, "");
        
        // 如果状态是"异常"，跳过
        if (status == "异常") {
            continue;
        }
        
        QString modelName = record.modelType;
        
        // 如果车型不在车型列表中，跳过
        if (!modelTrayCount.contains(modelName)) {
            continue;
        }
        
        // 正常取出，托数+1
        modelTrayCount[modelName]++;
    }
    
    // 统计每个车型的ED线数量（从ED2可视化界面中统计）
    QMap<QString, int> modelEdLineCount;  // 车型名称 -> ED线数量
    
    // 初始化所有车型的ED线数量为0
    for (const ModelManager::ModelInfo &model : allModels) {
        modelEdLineCount[model.name] = 0;
    }
    
    // 从可视化界面获取ED2位置数据，统计每个车型的ED线数量（只统计状态为"正常"的位置）
    QList<PositionData> ed2Positions = ui->ed2LineWidget->getPositionData();
    for (const PositionData &pos : ed2Positions) {
        if (!pos.isEmpty && !pos.modelType.isEmpty()) {
            // 只统计状态为"正常"的位置（异常状态不计入ED线）
            QString status = pos.status.isEmpty() ? "正常" : pos.status;
            if (status == "正常") {
                QString modelName = pos.modelType;
                if (modelEdLineCount.contains(modelName)) {
                    modelEdLineCount[modelName] += 1;  // 每个槽位算1托，不乘车型绑定的数量
                }
            }
        }
    }
    
    // 确保表格有9列
    ui->tableWidget->setColumnCount(9);
    
    // 计算需要的行数（每行显示3个车型，所以需要 (车型数 + 2) / 3 行）
    int rowCount = (allModels.size() + 2) / 3;
    ui->tableWidget->setRowCount(rowCount);
    
    // 填充表格
    for (int i = 0; i < allModels.size(); ++i) {
        const ModelManager::ModelInfo &model = allModels[i];
        int row = i / 3;  // 每行3个车型
        int col = (i % 3) * 3;  // 第一组：col=0,1,2；第二组：col=3,4,5；第三组：col=6,7,8
        
        // 设置车型名称
        QTableWidgetItem *nameItem = new QTableWidgetItem(model.name);
        nameItem->setTextAlignment(Qt::AlignCenter);
        ui->tableWidget->setItem(row, col, nameItem);
        
        // 设置搬出统计
        int trayCount = modelTrayCount.value(model.name, 0);
        QTableWidgetItem *trayItem = new QTableWidgetItem(QString::number(trayCount));
        trayItem->setTextAlignment(Qt::AlignCenter);
        ui->tableWidget->setItem(row, col + 1, trayItem);
        
        // 设置ED线数量
        int edLineCount = modelEdLineCount.value(model.name, 0);
        QTableWidgetItem *edLineItem = new QTableWidgetItem(QString::number(edLineCount));
        edLineItem->setTextAlignment(Qt::AlignCenter);
        ui->tableWidget->setItem(row, col + 2, edLineItem);
    }
    
    // 如果车型数不是3的倍数，清空最后一行的剩余列
    int remainder = allModels.size() % 3;
    if (remainder != 0) {
        int lastRow = rowCount - 1;
        // 从剩余位置开始清空到第9列
        for (int col = remainder * 3; col < 9; col++) {
            if (ui->tableWidget->item(lastRow, col) == nullptr) {
                QTableWidgetItem *emptyItem = new QTableWidgetItem("");
                emptyItem->setTextAlignment(Qt::AlignCenter);
                ui->tableWidget->setItem(lastRow, col, emptyItem);
            }
        }
    }
    
    qCInfo(logData) << QString("ED2统计表格已更新，显示%1个车型，%2").arg(allModels.size()).arg(isDayShift ? "白班" : "夜班");
}

void MainWindow::updateED3StatisticsTable()
{
    // 获取所有车型
    QList<ModelManager::ModelInfo> allModels = m_modelManager->getAllModels();
    
    // 获取当前班次的时间范围（使用保存的班次时间设置）
    QDateTime startTime, endTime;
    getCurrentShiftTimeRange(startTime, endTime);
    
    // 判断是早班还是晚班（用于日志显示）
    bool isDayShift = false;
    QString dayShiftStartStr = m_database->loadSystemConfig("day_shift_start", "07:15");
    QString dayShiftEndStr = m_database->loadSystemConfig("day_shift_end", "17:30");
    QTime dayShiftStart = QTime::fromString(dayShiftStartStr, "HH:mm");
    QTime dayShiftEnd = QTime::fromString(dayShiftEndStr, "HH:mm");
    if (!dayShiftStart.isValid()) dayShiftStart = QTime(7, 15);
    if (!dayShiftEnd.isValid()) dayShiftEnd = QTime(17, 30);
    
    QDateTime now = QDateTime::currentDateTime();
    QTime currentTime = now.time();
    if (dayShiftEnd >= dayShiftStart) {
        // 早班不跨天
        isDayShift = (currentTime >= dayShiftStart && currentTime < dayShiftEnd);
    } else {
        // 早班跨天（理论上不应该，但处理一下）
        isDayShift = !(currentTime >= dayShiftEnd && currentTime < dayShiftStart);
    }
    
    qCInfo(logData) << QString("ED3统计表格更新 - %1，时间范围: %2 到 %3")
                    .arg(isDayShift ? "早班" : "晚班")
                    .arg(startTime.toString("yyyy-MM-dd HH:mm:ss"))
                    .arg(endTime.toString("yyyy-MM-dd HH:mm:ss"));
    
    // 获取所有ED3数据记录
    QList<DataModel::TrayRecord> allRecords = m_dataModelED3->getAllRecords();
    
    // 统计每个车型的托数
    // 只统计正常取出的记录，正常取出+1
    QMap<QString, int> modelTrayCount;  // 车型名称 -> 托数
    
    // 初始化所有车型的托数为0
    for (const ModelManager::ModelInfo &model : allModels) {
        modelTrayCount[model.name] = 0;
    }
    
    // 遍历所有记录，统计托数
    for (const DataModel::TrayRecord &record : allRecords) {
        // 只统计ED3生产线的记录
        if (record.lineName != "ED3生产线") {
            continue;
        }
        
        // 只统计"物品取出"操作的记录
        if (!record.operation.contains("取出")) {
            continue;
        }
        
        // 检查记录时间是否在时间范围内
        if (record.recordTime < startTime || record.recordTime > endTime) {
            continue;
        }
        
        // 检查记录状态是否为"正常取出"
        // 使用记录的唯一标识（时间+车型+操作）作为key查找状态
        QString statusKey = QString("%1|%2|%3")
                           .arg(record.recordTime.toString("yyyy-MM-dd hh:mm:ss"))
                           .arg(record.modelType)
                           .arg(record.operation);
        
        QString status = m_ed3RecordStatusMap.value(statusKey, "");
        
        // 如果状态是"异常"，跳过
        if (status == "异常") {
            continue;
        }
        
        QString modelName = record.modelType;
        
        // 如果车型不在车型列表中，跳过
        if (!modelTrayCount.contains(modelName)) {
            continue;
        }
        
        // 正常取出，托数+1
        modelTrayCount[modelName]++;
    }
    
    // 统计每个车型的ED线数量（从ED3可视化界面中统计）
    QMap<QString, int> modelEdLineCount;  // 车型名称 -> ED线数量
    
    // 初始化所有车型的ED线数量为0
    for (const ModelManager::ModelInfo &model : allModels) {
        modelEdLineCount[model.name] = 0;
    }
    
    // 从可视化界面获取ED3位置数据，统计每个车型的ED线数量（只统计状态为"正常"的位置）
    QList<PositionData> ed3Positions = ui->ed3LineWidget->getPositionData();
    for (const PositionData &pos : ed3Positions) {
        if (!pos.isEmpty && !pos.modelType.isEmpty()) {
            // 只统计状态为"正常"的位置（异常状态不计入ED线）
            QString status = pos.status.isEmpty() ? "正常" : pos.status;
            if (status == "正常") {
                QString modelName = pos.modelType;
                if (modelEdLineCount.contains(modelName)) {
                    modelEdLineCount[modelName] += 1;  // 每个槽位算1托，不乘车型绑定的数量
                }
            }
        }
    }
    
    // 确保表格有9列
    ui->tableWidget_2->setColumnCount(9);
    
    // 计算需要的行数（每行显示3个车型，所以需要 (车型数 + 2) / 3 行）
    int rowCount = (allModels.size() + 2) / 3;
    ui->tableWidget_2->setRowCount(rowCount);
    
    // 填充表格
    for (int i = 0; i < allModels.size(); ++i) {
        const ModelManager::ModelInfo &model = allModels[i];
        int row = i / 3;  // 每行3个车型
        int col = (i % 3) * 3;  // 第一组：col=0,1,2；第二组：col=3,4,5；第三组：col=6,7,8
        
        // 设置车型名称
        QTableWidgetItem *nameItem = new QTableWidgetItem(model.name);
        nameItem->setTextAlignment(Qt::AlignCenter);
        ui->tableWidget_2->setItem(row, col, nameItem);
        
        // 设置搬出统计
        int trayCount = modelTrayCount.value(model.name, 0);
        QTableWidgetItem *trayItem = new QTableWidgetItem(QString::number(trayCount));
        trayItem->setTextAlignment(Qt::AlignCenter);
        ui->tableWidget_2->setItem(row, col + 1, trayItem);
        
        // 设置ED线数量
        int edLineCount = modelEdLineCount.value(model.name, 0);
        QTableWidgetItem *edLineItem = new QTableWidgetItem(QString::number(edLineCount));
        edLineItem->setTextAlignment(Qt::AlignCenter);
        ui->tableWidget_2->setItem(row, col + 2, edLineItem);
    }
    
    // 如果车型数不是3的倍数，清空最后一行的剩余列
    int remainder = allModels.size() % 3;
    if (remainder != 0) {
        int lastRow = rowCount - 1;
        // 从剩余位置开始清空到第9列
        for (int col = remainder * 3; col < 9; col++) {
            if (ui->tableWidget_2->item(lastRow, col) == nullptr) {
                QTableWidgetItem *emptyItem = new QTableWidgetItem("");
                emptyItem->setTextAlignment(Qt::AlignCenter);
                ui->tableWidget_2->setItem(lastRow, col, emptyItem);
            }
        }
    }
    
    qCInfo(logData) << QString("ED3统计表格已更新，显示%1个车型，%2").arg(allModels.size()).arg(isDayShift ? "白班" : "夜班");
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
    // 通过工作线程连接
    m_tcpWorkerThread->connectToServer(ipAddress, port);
    qCInfo(logData) << QString("正在连接到服务器 %1:%2...").arg(ipAddress).arg(port);
}

void MainWindow::onDisconnectFromServer()
{
    qCInfo(logData) << "用户请求断开PLC连接";
    // 停止自动重连
    m_tcpWorkerThread->stopAutoReconnect();
    m_tcpWorkerThread->disconnectFromServer();
}

// 服务端TCP通讯相关方法
void MainWindow::onConnectToServerConnection()
{
    QString ipAddress = ui->lineEdit_server_ip_address->text().trimmed();
    int port = ui->spinBox_server_port_number->value();
    
    qCInfo(logData) << QString("尝试连接到服务端: %1:%2").arg(ipAddress).arg(port);
    
    if (ipAddress.isEmpty()) {
        QMessageBox::warning(this, "警告", "请输入服务器IP地址！");
        ui->lineEdit_server_ip_address->setFocus();
        return;
    }
    
    // 禁用连接按钮，启用断开按钮
    ui->pushButton_connect_server->setEnabled(false);
    ui->pushButton_disconnect_server->setEnabled(true);
    
    // 尝试连接
    m_serverTcpWorkerThread->connectToServer(ipAddress, port);
    qCInfo(logData) << QString("正在连接到服务端 %1:%2...").arg(ipAddress).arg(port);
}

void MainWindow::onDisconnectFromServerConnection()
{
    qCInfo(logData) << "用户请求断开服务端连接";
    m_serverTcpWorkerThread->disconnectFromServer();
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

void MainWindow::onSaveServerConfig()
{
    qCInfo(logData) << "保存服务端配置";
    
    // 获取UI中的配置值
    QString serverHost = ui->lineEdit_server_ip_address->text().trimmed();
    int serverPort = ui->spinBox_server_port_number->value();
    
    // 验证配置
    if (serverHost.isEmpty()) {
        QMessageBox::warning(this, "警告", "服务器IP地址不能为空！");
        return;
    }
    
    // 加载当前配置以保留自动重连设置
    ServerConfig config = m_database->loadServerConfig();
    config.serverHost = serverHost;
    config.serverPort = serverPort;
    
    // 保存到数据库
    if (m_database->saveServerConfig(config)) {
        QMessageBox::information(this, "成功", "服务端配置已保存到数据库！");
        qCInfo(logData) << QString("服务端配置已保存 - 服务器:%1:%2").arg(serverHost).arg(serverPort);
    } else {
        QMessageBox::critical(this, "错误", "服务端配置保存失败！");
        qCWarning(logData) << "服务端配置保存失败";
    }
}

void MainWindow::onSaveDatabaseConfig()
{
    qCInfo(logData) << "保存数据库配置";
    
    // 获取UI中的配置值
    QString hostName = ui->lineEdit_db_host->text().trimmed();
    int port = ui->spinBox_db_port->value();
    QString databaseName = ui->lineEdit_db_name->text().trimmed();
    QString userName = ui->lineEdit_db_user->text().trimmed();
    QString password = ui->lineEdit_db_password->text();
    
    // 验证配置
    if (hostName.isEmpty()) {
        QMessageBox::warning(this, "警告", "数据库主机地址不能为空！");
        return;
    }
    if (databaseName.isEmpty()) {
        QMessageBox::warning(this, "警告", "数据库名称不能为空！");
        return;
    }
    if (userName.isEmpty()) {
        QMessageBox::warning(this, "警告", "数据库用户名不能为空！");
        return;
    }
    
    // 保存到配置文件
    saveDatabaseConfigToFile(hostName, port, databaseName, userName, password);
    
    QMessageBox::information(this, "成功", "数据库配置已保存到配置文件！\n请重启程序使配置生效。");
    qCInfo(logData) << QString("数据库配置已保存 - 主机:%1, 端口:%2, 数据库:%3, 用户:%4")
                    .arg(hostName).arg(port).arg(databaseName).arg(userName);
}

void MainWindow::onTestDatabaseConnection()
{
    qCInfo(logData) << "测试数据库连接";
    
    // 获取UI中的配置值
    QString hostName = ui->lineEdit_db_host->text().trimmed();
    int port = ui->spinBox_db_port->value();
    QString databaseName = ui->lineEdit_db_name->text().trimmed();
    QString userName = ui->lineEdit_db_user->text().trimmed();
    QString password = ui->lineEdit_db_password->text();
    
    // 验证配置
    if (hostName.isEmpty() || databaseName.isEmpty() || userName.isEmpty()) {
        QMessageBox::warning(this, "警告", "请填写完整的数据库配置信息！");
        return;
    }
    
    // 创建临时数据库连接进行测试
    QSqlDatabase testDb = QSqlDatabase::addDatabase("QMYSQL", "TestConnection");
    testDb.setHostName(hostName);
    testDb.setPort(port);
    testDb.setDatabaseName(databaseName);
    testDb.setUserName(userName);
    testDb.setPassword(password);
    testDb.setConnectOptions("CLIENT_SSL=0");
    
    // 尝试连接
    if (testDb.open()) {
        QMessageBox::information(this, "成功", QString("数据库连接测试成功！\n\n主机: %1\n端口: %2\n数据库: %3\n用户: %4")
                                .arg(hostName).arg(port).arg(databaseName).arg(userName));
        testDb.close();
        qCInfo(logData) << "数据库连接测试成功";
    } else {
        QString errorMsg = testDb.lastError().text();
        QMessageBox::critical(this, "失败", QString("数据库连接测试失败！\n\n错误信息: %1").arg(errorMsg));
        qCWarning(logData) << "数据库连接测试失败:" << errorMsg;
    }
    
    // 移除测试连接
    QSqlDatabase::removeDatabase("TestConnection");
}

void MainWindow::onSaveShiftSettings()
{
    qCInfo(logData) << "保存班次时间设置";
    
    // 获取早班时间
    QTime dayShiftStart = ui->timeEdit_day_shift_start->time();
    QTime dayShiftEnd = ui->timeEdit_day_shift_end->time();
    
    // 获取晚班时间
    QTime nightShiftStart = ui->timeEdit_night_shift_start->time();
    QTime nightShiftEnd = ui->timeEdit_night_shift_end->time();
    
    // 验证早班时间设置（同一天，开始时间必须小于结束时间）
    if (dayShiftStart >= dayShiftEnd) {
        QMessageBox::warning(this, "警告", "早班开始时间必须小于结束时间！");
        return;
    }
    
    // 验证晚班时间设置（允许跨天，如果结束时间小于开始时间，说明是跨天的）
    // 对于跨天的晚班，结束时间会小于开始时间（例如：17:30到07:15），这是正常的
    // 但如果开始时间和结束时间相同，则无效
    if (nightShiftStart == nightShiftEnd) {
        QMessageBox::warning(this, "警告", "晚班开始时间和结束时间不能相同！");
        return;
    }
    
    // 保存到数据库
    bool success = true;
    success &= m_database->saveSystemConfig("day_shift_start", dayShiftStart.toString("HH:mm"));
    success &= m_database->saveSystemConfig("day_shift_end", dayShiftEnd.toString("HH:mm"));
    success &= m_database->saveSystemConfig("night_shift_start", nightShiftStart.toString("HH:mm"));
    success &= m_database->saveSystemConfig("night_shift_end", nightShiftEnd.toString("HH:mm"));
    
    if (success) {
        QMessageBox::information(this, "成功", "班次时间设置已保存！");
        qCInfo(logData) << QString("班次时间设置已保存 - 早班: %1-%2, 晚班: %3-%4")
                       .arg(dayShiftStart.toString("HH:mm"))
                       .arg(dayShiftEnd.toString("HH:mm"))
                       .arg(nightShiftStart.toString("HH:mm"))
                       .arg(nightShiftEnd.toString("HH:mm"));
        
        // 刷新所有依赖班次时间范围的表格数据
        qCInfo(logData) << "刷新所有依赖班次时间范围的表格数据";
        
        // 1. 刷新电泳数据记录表格（ED2和ED3）- 只显示当前班次的记录
        refreshTrayRecordsForCurrentShift();
        
        // 2. 更新ED2统计表格（基于当前班次时间范围）
        updateED2StatisticsTable();
        
        // 3. 更新ED3统计表格（基于当前班次时间范围）
        updateED3StatisticsTable();
        
        // 4. 更新AGT滑槽记录表格（只显示当前班次的记录）
        loadAgtSlotRecordsFromDatabase();
        
        // 5. 更新总装记录表格（只显示当前班次的记录）
        loadAssemblyRecordsFromDatabase();
        
        // 6. 更新总装引取表格（基于当前班次时间范围）
        updateAssemblyPickupTable();
        
        qCInfo(logData) << "所有表格数据已刷新完成";
    } else {
        QMessageBox::critical(this, "错误", "保存班次时间设置失败！");
        qCWarning(logData) << "保存班次时间设置失败";
    }
}

void MainWindow::loadShiftSettings()
{
    qCInfo(logData) << "加载班次时间设置";
    
    // 从数据库加载早班时间（默认：07:15-17:30）
    QString dayShiftStartStr = m_database->loadSystemConfig("day_shift_start", "07:15");
    QString dayShiftEndStr = m_database->loadSystemConfig("day_shift_end", "17:30");
    
    // 从数据库加载晚班时间（默认：17:30-07:15）
    QString nightShiftStartStr = m_database->loadSystemConfig("night_shift_start", "17:30");
    QString nightShiftEndStr = m_database->loadSystemConfig("night_shift_end", "07:15");
    
    // 解析时间字符串
    QTime dayShiftStart = QTime::fromString(dayShiftStartStr, "HH:mm");
    QTime dayShiftEnd = QTime::fromString(dayShiftEndStr, "HH:mm");
    QTime nightShiftStart = QTime::fromString(nightShiftStartStr, "HH:mm");
    QTime nightShiftEnd = QTime::fromString(nightShiftEndStr, "HH:mm");
    
    // 如果解析失败，使用默认值
    if (!dayShiftStart.isValid()) dayShiftStart = QTime(7, 15);
    if (!dayShiftEnd.isValid()) dayShiftEnd = QTime(17, 30);
    if (!nightShiftStart.isValid()) nightShiftStart = QTime(17, 30);
    if (!nightShiftEnd.isValid()) nightShiftEnd = QTime(7, 15);
    
    // 设置到UI
    ui->timeEdit_day_shift_start->setTime(dayShiftStart);
    ui->timeEdit_day_shift_end->setTime(dayShiftEnd);
    ui->timeEdit_night_shift_start->setTime(nightShiftStart);
    ui->timeEdit_night_shift_end->setTime(nightShiftEnd);
    
    qCInfo(logData) << QString("班次时间设置已加载 - 早班: %1-%2, 晚班: %3-%4")
                   .arg(dayShiftStart.toString("HH:mm"))
                   .arg(dayShiftEnd.toString("HH:mm"))
                   .arg(nightShiftStart.toString("HH:mm"))
                   .arg(nightShiftEnd.toString("HH:mm"));
}

void MainWindow::refreshTrayRecordsForCurrentShift()
{
    qCInfo(logData) << "刷新电泳数据记录表格，只显示当前班次的记录";
    
    // 获取当前班次的时间范围
    QDateTime shiftStart, shiftEnd;
    getCurrentShiftTimeRange(shiftStart, shiftEnd);
    
    // 清空ED2和ED3数据模型
    m_dataModel->clearRecords();
    m_dataModelED3->clearRecords();
    m_ed2RecordStatusMap.clear();
    m_ed3RecordStatusMap.clear();
    
    // 清空表格
    ui->tableWidget_data->setRowCount(0);
    ui->tableWidget_ed3_data->setRowCount(0);
    
    // 设置加载数据标志，避免实时更新
    m_isLoadingData = true;
    
    // 加载ED2当前班次的数据记录
    QList<TrayRecord> ed2Records = m_database->loadTrayRecordsByTimeRange(shiftStart, shiftEnd, "ED2");
    for (const TrayRecord &record : ed2Records) {
        DataModel::TrayRecord trayRecord;
        trayRecord.recordTime = record.recordTime;
        trayRecord.lineName = record.lineName;
        trayRecord.position = record.position;
        trayRecord.trayType = record.trayType;
        trayRecord.modelType = record.modelType;
        trayRecord.operation = record.operation;
        
        // 保存状态到映射中
        QString statusKey = QString("%1|%2|%3")
                           .arg(record.recordTime.toString("yyyy-MM-dd hh:mm:ss"))
                           .arg(record.modelType)
                           .arg(record.operation);
        m_ed2RecordStatusMap[statusKey] = record.status;
        
        m_dataModel->addRecord(trayRecord);
    }
    
    // 加载ED3当前班次的数据记录
    QList<TrayRecord> ed3Records = m_database->loadTrayRecordsByTimeRange(shiftStart, shiftEnd, "ED3");
    for (const TrayRecord &record : ed3Records) {
        DataModel::TrayRecord trayRecord;
        trayRecord.recordTime = record.recordTime;
        trayRecord.lineName = record.lineName;
        trayRecord.position = record.position;
        trayRecord.trayType = record.trayType;
        trayRecord.modelType = record.modelType;
        trayRecord.operation = record.operation;
        
        // 保存状态到映射中
        QString statusKey = QString("%1|%2|%3")
                           .arg(record.recordTime.toString("yyyy-MM-dd hh:mm:ss"))
                           .arg(record.modelType)
                           .arg(record.operation);
        m_ed3RecordStatusMap[statusKey] = record.status;
        
        m_dataModelED3->addRecord(trayRecord);
    }
    
    // 重置加载数据标志
    m_isLoadingData = false;
    
    // 更新统计表格
    updateED2StatisticsTable();
    updateED3StatisticsTable();
    
    qCInfo(logData) << QString("已刷新电泳数据记录表格 - ED2: %1条, ED3: %2条").arg(ed2Records.size()).arg(ed3Records.size());
}

void MainWindow::onDeleteRecordsBeforeDate()
{
    qCInfo(logData) << "用户请求删除历史记录";
    
    // 获取选中的日期
    QDate selectedDate = ui->dateEdit_delete_date->date();
    QDateTime deleteDate = QDateTime(selectedDate, QTime(0, 0, 0));
    
    // 确认对话框
    QString confirmMessage = QString("确定要删除 %1 之前的所有记录吗？\n\n"
                                    "此操作将删除：\n"
                                    "- ED2生产线的所有历史记录\n"
                                    "- ED3生产线的所有历史记录\n\n"
                                    "此操作不可恢复！")
                            .arg(selectedDate.toString("yyyy-MM-dd"));
    
    int ret = QMessageBox::question(this, "确认删除", confirmMessage, 
                                   QMessageBox::Yes | QMessageBox::No,
                                   QMessageBox::No);
    
    if (ret != QMessageBox::Yes) {
        qCInfo(logData) << "用户取消删除操作";
        return;
    }
    
    qCInfo(logData) << QString("开始删除 %1 之前的记录").arg(selectedDate.toString("yyyy-MM-dd"));
    
    // 删除ED2记录
    bool ed2Success = m_database->deleteTrayRecordsBeforeDate(deleteDate, "ED2");
    
    // 删除ED3记录
    bool ed3Success = m_database->deleteTrayRecordsBeforeDate(deleteDate, "ED3");
    
    if (ed2Success && ed3Success) {
        // 重新加载数据
        qCInfo(logData) << "删除成功，重新加载数据";
        
        // 清空数据模型和表格
        m_dataModel->clearRecords();
        m_dataModelED3->clearRecords();
        ui->tableWidget_data->setRowCount(0);
        ui->tableWidget_ed3_data->setRowCount(0);
        
        // 从数据库重新加载数据
        m_isLoadingData = true;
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
        m_isLoadingData = false;
        
        // 更新状态
        updateStatus();
        
        QMessageBox::information(this, "成功", QString("已成功删除 %1 之前的所有记录！").arg(selectedDate.toString("yyyy-MM-dd")));
        qCInfo(logData) << "历史记录删除完成";
    } else {
        QMessageBox::warning(this, "警告", "删除记录时发生错误，请查看日志！");
        qCWarning(logData) << "删除历史记录失败";
    }
}

void MainWindow::onTcpConnected()
{
    qCInfo(logData) << "PLC TCP连接已建立";
    m_tcpConnected = true;  // 更新连接状态缓存
    QDateTime now = QDateTime::currentDateTime();
    if (!m_plcFirstConnectedTime.isValid()) {
        m_plcFirstConnectedTime = now;
    }
    m_plcLastConnectedTime = now;
    updateConnectionStatus();
    
    // 更新按钮状态
    ui->pushButton_connect->setEnabled(false);
    ui->pushButton_disconnect->setEnabled(true);
}

void MainWindow::onTcpDisconnected()
{
    qCInfo(logData) << "PLC TCP连接已断开";
    m_tcpConnected = false;
    if (m_plcFirstConnectedTime.isValid()) {
        m_plcDisconnectCount++;
        ConnectionDisconnectLog::log("PLC连接", m_plcDisconnectCount, m_plcFirstConnectedTime, m_plcLastConnectedTime);
    }
    updateConnectionStatus();
    
    // 更新按钮状态
    ui->pushButton_connect->setEnabled(true);
    ui->pushButton_disconnect->setEnabled(false);
}

// 服务端TCP连接相关槽函数
void MainWindow::onServerTcpConnected()
{
    qCInfo(logData) << "服务端TCP连接已建立";
    m_serverTcpConnected = true;  // 更新连接状态缓存
    QDateTime now = QDateTime::currentDateTime();
    if (!m_serverFirstConnectedTime.isValid()) {
        m_serverFirstConnectedTime = now;
    }
    m_serverLastConnectedTime = now;
    updateServerConnectionStatus();
    
    // 更新按钮状态
    ui->pushButton_connect_server->setEnabled(false);
    ui->pushButton_disconnect_server->setEnabled(true);
    
    // 启动定时上报
    startPeriodicReport();
    
    // 启动心跳包定时器（30秒后发送第一次ping）
    m_serverHeartbeatRetryCount = 0;
    m_serverHeartbeatResponseTimer->stop();
    m_serverHeartbeatTimer->start();
    qCInfo(logData) << "服务端心跳包定时器已启动";
}

void MainWindow::onServerTcpDisconnected()
{
    qCInfo(logData) << "服务端TCP连接已断开";
    m_serverTcpConnected = false;
    m_serverTcpJsonBuffer.clear();
    if (m_serverFirstConnectedTime.isValid()) {
        m_serverDisconnectCount++;
        ConnectionDisconnectLog::log("服务端连接", m_serverDisconnectCount, m_serverFirstConnectedTime, m_serverLastConnectedTime);
    }
    updateServerConnectionStatus();
    
    // 更新按钮状态
    ui->pushButton_connect_server->setEnabled(true);
    ui->pushButton_disconnect_server->setEnabled(false);
    
    // 停止定时上报
    stopPeriodicReport();
    
    // 停止心跳包定时器
    m_serverHeartbeatTimer->stop();
    m_serverHeartbeatResponseTimer->stop();
    qCInfo(logData) << "服务端心跳包定时器已停止";
}

void MainWindow::onServerTcpDataReceived(const QByteArray &data)
{
    m_serverTcpJsonBuffer.append(data);

    while (true) {
        QByteArray jsonPayload;
        if (!extractCompleteJsonObject(m_serverTcpJsonBuffer, jsonPayload)) {
            break;
        }
        qCInfo(logData) << QString("接收到服务端JSON数据，大小: %1 字节").arg(jsonPayload.size());
        processServerJsonPayload(jsonPayload);
    }

    if (m_serverTcpJsonBuffer.size() > 1024 * 1024) {
        qCWarning(logData) << "服务端JSON缓冲区过大，已清空";
        m_serverTcpJsonBuffer.clear();
    }
}

void MainWindow::processServerJsonPayload(const QByteArray &jsonBytes)
{
    QJsonParseError parseError;
    const QJsonDocument jsonDoc = parseServerJsonDocument(jsonBytes, &parseError);
    if (parseError.error != QJsonParseError::NoError || !jsonDoc.isObject()) {
        qCWarning(logData) << QString("服务端JSON解析失败: %1, 偏移: %2, 数据预览: %3")
                              .arg(parseError.errorString())
                              .arg(parseError.offset)
                              .arg(QString::fromUtf8(jsonBytes.left(120)));
        return;
    }

    const QJsonObject obj = jsonDoc.object();
    if (obj.value(QStringLiteral("message")).toString() == QLatin1String("pong")
        && obj.value(QStringLiteral("success")).toBool()) {
        m_serverHeartbeatResponseTimer->stop();
        m_serverHeartbeatRetryCount = 0;
        m_serverHeartbeatTimer->start();  // 收到pong后重新启动，30秒后发下一轮ping
        qCInfo(logData) << "收到服务端心跳pong响应";
        return;
    }

    const QString packetType = obj.value(QStringLiteral("type")).toString();
    if (packetType == QLatin1String("vehicleparts")) {
        const QString action = obj.value(QStringLiteral("action")).toString();
        if (action == QLatin1String("insert")) {
            applyVehiclePartsFromServer(obj.value(QStringLiteral("databody")).toArray());
        } else {
            qCDebug(logData) << QString("忽略未处理的 vehicleparts action: %1").arg(action);
        }
        return;
    }

    qCDebug(logData) << QString("忽略未处理的服务端JSON type: %1").arg(packetType);
}

void MainWindow::applyVehiclePartsFromServer(const QJsonArray &databody)
{
    qCInfo(logData) << QString("开始同步服务端车型数据，共 %1 条").arg(databody.size());

    QMap<QString, ModelManager::ModelInfo> incoming;
    for (const QJsonValue &val : databody) {
        if (!val.isObject()) {
            continue;
        }
        const QJsonObject obj = val.toObject();
        const QString code = obj.value(QStringLiteral("vehicle_code")).toString().trimmed();
        if (code.isEmpty()) {
            qCWarning(logData) << "vehicleparts 条目缺少 vehicle_code，已跳过";
            continue;
        }

        const QString vehicleName = obj.value(QStringLiteral("vehicle_name")).toString().trimmed();
        const QString partName = obj.value(QStringLiteral("part_name")).toString().trimmed();
        const QString name = vehicleName + partName;
        if (name.isEmpty()) {
            qCWarning(logData) << QString("vehicleparts 条目车型名称为空，已跳过: %1").arg(code);
            continue;
        }

        ModelManager::ModelInfo info;
        info.code = code;
        info.assemblyNumber = obj.value(QStringLiteral("assembly_id")).toString().trimmed();
        info.name = name;
        const int qty = obj.value(QStringLiteral("storage_quantity")).toInt();
        info.quantity = qty > 0 ? qty : 1;
        incoming.insert(code, info);
    }

    const QList<ModelManager::ModelInfo> existing = m_modelManager->getAllModels();
    QStringList toRemove;
    for (const ModelManager::ModelInfo &model : existing) {
        if (!incoming.contains(model.code)) {
            toRemove.append(model.code);
        }
    }
    for (const QString &code : std::as_const(toRemove)) {
        m_modelManager->removeModel(code);
    }

    for (auto it = incoming.constBegin(); it != incoming.constEnd(); ++it) {
        const ModelManager::ModelInfo &info = it.value();
        if (m_modelManager->hasModel(info.code)) {
            ModelManager::ModelInfo updated = m_modelManager->getModelInfo(info.code);
            updated.assemblyNumber = info.assemblyNumber;
            updated.name = info.name;
            updated.quantity = info.quantity;
            m_modelManager->updateModel(info.code, updated);
        } else {
            m_modelManager->addModel(info.code, info.name, info.quantity, QStringLiteral("#D0FFD0"), info.assemblyNumber);
        }
    }

    ensureWarehouseRowsForAllModels();
    updateED2StatisticsTable();
    updateED3StatisticsTable();
    updateAssemblyPickupTable();
    updateSummaryModelComboBox();
    updateAssemblyModelComboBox();

    qCInfo(logData) << QString("服务端车型同步完成，当前车型数: %1").arg(m_modelManager->getModelCount());
}

void MainWindow::ensureWarehouseRowsForAllModels()
{
    const QList<ModelManager::ModelInfo> models = m_modelManager->getAllModels();
    for (const ModelManager::ModelInfo &model : models) {
        bool found = false;
        for (int i = 0; i < ui->tableWidget_warehouse->rowCount(); ++i) {
            QTableWidgetItem *codeItem = ui->tableWidget_warehouse->item(i, 0);
            if (!codeItem || codeItem->text() != model.code) {
                continue;
            }
            found = true;
            QTableWidgetItem *nameItem = ui->tableWidget_warehouse->item(i, 1);
            if (nameItem && nameItem->text() != model.name) {
                nameItem->setText(model.name);
                WarehouseArea warehouse;
                warehouse.modelCode = model.code;
                warehouse.modelName = model.name;
                QTableWidgetItem *maxStockItem = ui->tableWidget_warehouse->item(i, 2);
                QTableWidgetItem *standardStockItem = ui->tableWidget_warehouse->item(i, 3);
                QTableWidgetItem *minStockItem = ui->tableWidget_warehouse->item(i, 4);
                QTableWidgetItem *quantityItem = ui->tableWidget_warehouse->item(i, 6);
                QTableWidgetItem *fullTrayItem = ui->tableWidget_warehouse->item(i, 8);
                QTableWidgetItem *emptyTrayItem = ui->tableWidget_warehouse->item(i, 10);
                QTableWidgetItem *backupStockItem = ui->tableWidget_warehouse->item(i, 11);
                warehouse.maxStockPerUnit = maxStockItem ? maxStockItem->text().toInt() : 0;
                warehouse.standardStockPerUnit = standardStockItem ? standardStockItem->text().toInt() : 0;
                warehouse.minStockPerUnit = minStockItem ? minStockItem->text().toInt() : 0;
                warehouse.quantity = quantityItem ? quantityItem->text().toInt() : 0;
                warehouse.fullTrayCount = fullTrayItem ? fullTrayItem->text().toInt() : 0;
                warehouse.emptyTrayCount = emptyTrayItem ? emptyTrayItem->text().toInt() : 0;
                warehouse.backupStockPerUnit = backupStockItem ? backupStockItem->text().toInt() : 0;
                saveWarehouseAreaToDatabase(warehouse);
            }
            break;
        }
        if (found) {
            continue;
        }

        WarehouseArea warehouse;
        warehouse.modelCode = model.code;
        warehouse.modelName = model.name;
        warehouse.maxStockPerUnit = 0;
        warehouse.minStockPerUnit = 0;
        warehouse.standardStockPerUnit = 0;
        warehouse.quantity = 0;
        warehouse.fullTrayCount = 0;
        warehouse.emptyTrayCount = 0;
        warehouse.backupStockPerUnit = 0;
        addWarehouseTableRow(warehouse);
        saveWarehouseAreaToDatabase(warehouse);
        qCInfo(logData) << QString("库区补全车型行 - 代码:%1, 名称:%2").arg(model.code).arg(model.name);
    }
}

void MainWindow::onServerTcpError(const QString &error)
{
    qCWarning(logData) << QString("服务端TCP错误: %1").arg(error);
    
    // 更新按钮状态
    ui->pushButton_connect_server->setEnabled(true);
    ui->pushButton_disconnect_server->setEnabled(false);
}

void MainWindow::onServerConnectionStatusReceived(bool isConnected)
{
    m_serverTcpConnected = isConnected;
    updateServerConnectionStatus();
}

void MainWindow::onServerHeartbeatTimerTimeout()
{
    // 停止心跳定时器，发送ping后等待pong
    m_serverHeartbeatTimer->stop();
    m_serverHeartbeatRetryCount = 0;
    
    QJsonObject pingObj;
    pingObj.insert("action", "ping");
    QJsonDocument jsonDoc(pingObj);
    QString jsonData = jsonDoc.toJson(QJsonDocument::Compact);
    m_serverTcpWorkerThread->sendString(jsonData);
    qCInfo(logData) << "发送服务端心跳ping";
    
    m_serverHeartbeatResponseTimer->start(10000);  // 10秒内等待pong
}

void MainWindow::onServerHeartbeatResponseTimerTimeout()
{
    // 未收到pong，重发
    m_serverHeartbeatRetryCount++;
    if (m_serverHeartbeatRetryCount <= 3) {
        QJsonObject pingObj;
        pingObj.insert("action", "ping");
        QJsonDocument jsonDoc(pingObj);
        QString jsonData = jsonDoc.toJson(QJsonDocument::Compact);
        m_serverTcpWorkerThread->sendString(jsonData);
        qCWarning(logData) << QString("心跳未响应，第%1次重发").arg(m_serverHeartbeatRetryCount);
        m_serverHeartbeatResponseTimer->start(10000);  // 再等10秒
    } else {
        QMessageBox::warning(this, "通讯超时", "服务端心跳通讯超时，连续3次重发均未收到响应。\n连接保持不断开，将重新开始心跳检测。");
        qCWarning(logData) << "服务端心跳通讯超时，重发3次后均未响应";
        m_serverHeartbeatRetryCount = 0;
        m_serverHeartbeatResponseTimer->stop();
        m_serverHeartbeatTimer->start();  // 30秒后重新开始下一轮心跳
    }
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

void MainWindow::onConnectionStatusReceived(bool isConnected)
{
    m_tcpConnected = isConnected;
    updateConnectionStatus();
}

void MainWindow::updateConnectionStatus()
{
    // 更新PLC TCP连接状态标签
    QLabel *tcpStatusLabel = statusBar()->findChild<QLabel*>("tcpStatusLabel");
    if (tcpStatusLabel) {
        if (m_tcpConnected) {
            tcpStatusLabel->setText("PLC连接: 已连接");
            tcpStatusLabel->setStyleSheet("QLabel { color: green; font-weight: bold; padding: 2px 8px; }");
        } else {
            tcpStatusLabel->setText("PLC连接: 未连接");
            tcpStatusLabel->setStyleSheet("QLabel { color: red; font-weight: bold; padding: 2px 8px; }");
        }
    }
    
    // 更新原有的连接状态标签（如果存在）
    if (ui->label_connection_status) {
        if (m_tcpConnected) {
            ui->label_connection_status->setText("连接状态: 已连接");
            ui->label_connection_status->setStyleSheet("color: green; font-weight: bold;");
        } else {
            ui->label_connection_status->setText("连接状态: 未连接");
            ui->label_connection_status->setStyleSheet("color: red; font-weight: bold;");
        }
    }
    
    // 心跳机制已移除，显示为"无"
    if (ui->label_last_heartbeat) {
        ui->label_last_heartbeat->setText("最后心跳: 无");
    }
}

void MainWindow::updateServerConnectionStatus()
{
    // 更新服务端TCP连接状态标签
    QLabel *serverTcpStatusLabel = statusBar()->findChild<QLabel*>("serverTcpStatusLabel");
    if (serverTcpStatusLabel) {
        if (m_serverTcpConnected) {
            serverTcpStatusLabel->setText("服务端连接: 已连接");
            serverTcpStatusLabel->setStyleSheet("QLabel { color: green; font-weight: bold; padding: 2px 8px; }");
        } else {
            serverTcpStatusLabel->setText("服务端连接: 未连接");
            serverTcpStatusLabel->setStyleSheet("QLabel { color: red; font-weight: bold; padding: 2px 8px; }");
        }
    }
    
    // 更新服务端连接状态标签（如果存在）
    if (ui->label_server_connection_status) {
        if (m_serverTcpConnected) {
            ui->label_server_connection_status->setText("连接状态: 已连接");
            ui->label_server_connection_status->setStyleSheet("color: green; font-weight: bold;");
        } else {
            ui->label_server_connection_status->setText("连接状态: 未连接");
            ui->label_server_connection_status->setStyleSheet("color: red; font-weight: bold;");
        }
    }
}

void MainWindow::sendRecordToServer(const DataModel::TrayRecord &record)
{
    if (!m_tcpConnected) {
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
    
    // 通过工作线程发送数据
    m_tcpWorkerThread->sendString(jsonData);
    qCInfo(logData) << QString("数据已发送到服务器: %1").arg(record.modelType);
}

void MainWindow::sendAgtSlotRecordToServer(const AgtSlotRecord &record, int slotNumber)
{
    // 检查是否有客户端连接
    if (m_agtClients.isEmpty()) {
        qCDebug(logData) << "没有客户端连接，跳过发送AGT滑槽记录";
        return;
    }
    
    // 使用QJsonObject构造JSON格式的数据（更安全，自动处理转义）
    QJsonObject jsonObj;
    jsonObj["instructionType"] = "AGT滑槽指令";
    jsonObj["slotNumber"] = slotNumber;
    jsonObj["modelCode"] = record.modelCode;
    jsonObj["modelName"] = record.modelName;
    jsonObj["status"] = record.status;
    jsonObj["timestamp"] = record.recordTime.toString("yyyy-MM-dd HH:mm:ss");
    
    // 将JSON对象转换为字符串
    QJsonDocument jsonDoc(jsonObj);
    QString jsonData = jsonDoc.toJson(QJsonDocument::Compact);
    
    // 通过TCP服务端向所有连接的客户端发送数据
    sendAgtDataToClients(jsonData.toUtf8());
    qCInfo(logData) << QString("AGT滑槽记录已发送到客户端 - 滑槽:%1, 车型:%2, 状态:%3, 客户端数:%4")
                    .arg(slotNumber).arg(record.modelName).arg(record.status).arg(m_agtClients.size());
}

namespace {

/** 将 data 尽量完整写入 socket（处理大包单次 write 未写完的情况） */
static bool writeAllToSocket(QTcpSocket *socket, const QByteArray &data)
{
    if (!socket || socket->state() != QAbstractSocket::ConnectedState) {
        return false;
    }
    const char *ptr = data.constData();
    qint64 remaining = data.size();
    while (remaining > 0) {
        qint64 n = socket->write(ptr, remaining);
        if (n < 0) {
            qCWarning(logData) << QString("socket 写入失败: %1").arg(socket->errorString());
            return false;
        }
        if (n == 0) {
            if (!socket->waitForBytesWritten(30000)) {
                qCWarning(logData) << "socket waitForBytesWritten 超时";
                return false;
            }
            continue;
        }
        ptr += n;
        remaining -= n;
    }
    socket->flush();
    return true;
}

} // namespace

void MainWindow::sendAssemblyRecordsFullSnapshotToClient(QTcpSocket *client)
{
    if (!client) {
        return;
    }
    if (client->state() != QAbstractSocket::ConnectedState) {
        return;
    }

    QDateTime startTime, endTime;
    getCurrentShiftTimeRange(startTime, endTime);
    const QList<AssemblyRecord> records = m_database->loadAssemblyRecordsByTimeRange(startTime, endTime);

    QJsonArray arr;
    for (const AssemblyRecord &r : records) {
        QJsonObject item;
        item[QStringLiteral("modelName")] = r.modelName;
        item[QStringLiteral("time")] = r.recordDateTime.toString(QStringLiteral("yyyy-MM-dd hh:mm:ss"));
        arr.append(item);
    }

    QJsonObject root;
    root[QStringLiteral("instructionType")] = QStringLiteral("总装引取全量");
    root[QStringLiteral("recordCount")] = arr.size();
    root[QStringLiteral("shiftStart")] = startTime.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    root[QStringLiteral("shiftEnd")] = endTime.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    root[QStringLiteral("records")] = arr;

    const QByteArray payload = QJsonDocument(root).toJson(QJsonDocument::Compact);

    if (writeAllToSocket(client, payload)) {
        qCInfo(logData) << QString("已向新客户端发送总装引取全量，记录数: %1，载荷: %2 字节，班次: %3 ~ %4")
                               .arg(arr.size())
                               .arg(payload.size())
                               .arg(startTime.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")))
                               .arg(endTime.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));
    } else {
        qCWarning(logData) << QString("向新客户端发送总装引取全量失败，记录数: %1").arg(arr.size());
    }
}

void MainWindow::sendAssemblyRecordToClients(const QString &modelName)
{
    // 检查是否有客户端连接
    if (m_agtClients.isEmpty()) {
        qCDebug(logData) << "没有客户端连接，跳过发送总装记录";
        return;
    }
    
    // 先更新总装引取表格，确保数据是最新的
    updateAssemblyPickupTable();
    
    // 从总装引取表格获取对应车型的空实交换次数
    int exchangeCount = 0;
    QTableWidget *pickupTable = ui->tableWidget_assembly_pickup;
    for (int row = 0; row < pickupTable->rowCount(); row++) {
        QTableWidgetItem *nameItem = pickupTable->item(row, 0);  // 第0列是车型名称
        if (nameItem && nameItem->text() == modelName) {
            QTableWidgetItem *exchangeItem = pickupTable->item(row, 2);  // 第2列是空实交换次数
            if (exchangeItem) {
                exchangeCount = exchangeItem->text().toInt();
            }
            break;
        }
    }
    
    // 使用QJsonObject构造JSON格式的数据
    QJsonObject jsonObj;
    jsonObj["instructionType"] = "总装指令";
    jsonObj["modelName"] = modelName;
    jsonObj["exchangeCount"] = exchangeCount;
    jsonObj["timestamp"] = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
    
    // 将JSON对象转换为字符串
    QJsonDocument jsonDoc(jsonObj);
    QString jsonData = jsonDoc.toJson(QJsonDocument::Compact);
    
    // 通过TCP服务端向所有连接的客户端发送数据
    sendAgtDataToClients(jsonData.toUtf8());
    qCInfo(logData) << QString("总装记录已发送到客户端 - 车型:%1, 空实交换次数:%2, 客户端数:%3")
                    .arg(modelName).arg(exchangeCount).arg(m_agtClients.size());
}

void MainWindow::onTcpDataParsed(unsigned char status1, unsigned int value1, unsigned int value2,
                                unsigned char status2, unsigned int value3, unsigned int value4, const QString &timestamp)
{
    qCInfo(logData) << QString("TCP数据解析完成 - 状态1: 0x%1, 值1: %2, 值2: %3, 状态2: 0x%4, 值3: %5, 值4: %6")
                    .arg(status1, 2, 16, QChar('0')).arg(value1).arg(value2)
                    .arg(status2, 2, 16, QChar('0')).arg(value3).arg(value4);
    
    // 优先处理出口操作（第6字节为01 - 空托送出）
    if (status2 == 0x01) {
        qCInfo(logData) << "检测到出口操作（空托送出），查找匹配的车型";
        
        // 获取车型代码（value3是空托盘相关的车型代码）
        QString modelCode = QString::number(value3);
        
        // 检查车型代码是否绑定
        if (m_modelManager->hasModel(modelCode)) {
            // 车型已绑定，获取车型信息
            ModelManager::ModelInfo modelInfo = m_modelManager->getModelInfo(modelCode);
            QString modelName = modelInfo.name;
            
            qCInfo(logData) << QString("出口操作 - 车型代码:%1, 车型名称:%2").arg(modelCode).arg(modelName);
            
            // 在取出之前，先从可视化界面获取位置数据，检查所有异常位置是否有addEmptyTray标志
            // 注意：需要检查所有异常位置，而不仅仅是目标车型，因为removeDataAtExitWithModelMatch可能会先出掉其他异常车型
            // 优先从可视化界面获取，因为可视化界面是最新的数据
            QList<PositionData> ed2Positions = ui->ed2LineWidget->getPositionData();
            for (const PositionData &pos : ed2Positions) {
                if (pos.status == "异常" && pos.addEmptyTray && !pos.isEmpty) {
                    m_ed2ExitAddEmptyTrayMap[pos.modelType] = true;
                    qCInfo(logData) << QString("ED2位置%1的异常车型%2设置了addEmptyTray标志（从可视化界面获取）").arg(pos.position).arg(pos.modelType);
                }
            }
            // 如果可视化界面没有，再从数据库加载作为备份
            QList<PositionData> ed2DbPositions = m_database->loadPositionData("ED2");
            for (const PositionData &pos : ed2DbPositions) {
                if (pos.status == "异常" && pos.addEmptyTray && !pos.isEmpty) {
                    // 如果映射中还没有，才添加（可视化界面优先）
                    if (!m_ed2ExitAddEmptyTrayMap.contains(pos.modelType)) {
                        m_ed2ExitAddEmptyTrayMap[pos.modelType] = true;
                        qCInfo(logData) << QString("ED2位置%1的异常车型%2设置了addEmptyTray标志（从数据库获取）").arg(pos.position).arg(pos.modelType);
                    }
                }
            }
            QList<PositionData> ed3Positions = ui->ed3LineWidget->getPositionData();
            for (const PositionData &pos : ed3Positions) {
                if (pos.status == "异常" && pos.addEmptyTray && !pos.isEmpty) {
                    m_ed3ExitAddEmptyTrayMap[pos.modelType] = true;
                    qCInfo(logData) << QString("ED3位置%1的异常车型%2设置了addEmptyTray标志（从可视化界面获取）").arg(pos.position).arg(pos.modelType);
                }
            }
            // 如果可视化界面没有，再从数据库加载作为备份
            QList<PositionData> ed3DbPositions = m_database->loadPositionData("ED3");
            for (const PositionData &pos : ed3DbPositions) {
                if (pos.status == "异常" && pos.addEmptyTray && !pos.isEmpty) {
                    // 如果映射中还没有，才添加（可视化界面优先）
                    if (!m_ed3ExitAddEmptyTrayMap.contains(pos.modelType)) {
                        m_ed3ExitAddEmptyTrayMap[pos.modelType] = true;
                        qCInfo(logData) << QString("ED3位置%1的异常车型%2设置了addEmptyTray标志（从数据库获取）").arg(pos.position).arg(pos.modelType);
                    }
                }
            }
            
            // 从ED2和ED3可视化界面查找并取出匹配的车型
            bool ed2Removed = ui->ed2LineWidget->removeDataAtExitWithModelMatch(modelName);
            bool ed3Removed = ui->ed3LineWidget->removeDataAtExitWithModelMatch(modelName);
            
            if (ed2Removed || ed3Removed) {
                qCInfo(logData) << QString("车型%1已从出口取出").arg(modelName);
            } else {
                // 匹配失败，检查是否有正常状态的车型（但不匹配）
                // 从ED2和ED3可视化界面获取位置数据，查找第一个正常状态的车型
                QList<PositionData> ed2Positions = ui->ed2LineWidget->getPositionData();
                QList<PositionData> ed3Positions = ui->ed3LineWidget->getPositionData();
                
                QString actualModelName = "";
                QString lineName = "";
                int quantity = 0;
                
                // 查找ED2中第一个正常状态的车型
                for (const PositionData &pos : ed2Positions) {
                    if (!pos.isEmpty && pos.status == "正常") {
                        actualModelName = pos.modelType;
                        lineName = "ED2生产线";
                        quantity = pos.quantity;
                        break;
                    }
                }
                
                // 如果ED2没找到，查找ED3
                if (actualModelName.isEmpty()) {
                    for (const PositionData &pos : ed3Positions) {
                        if (!pos.isEmpty && pos.status == "正常") {
                            actualModelName = pos.modelType;
                            lineName = "ED3生产线";
                            quantity = pos.quantity;
                            break;
                        }
                    }
                }
                
                if (!actualModelName.isEmpty()) {
                    // 找到了正常状态的车型，但不匹配，创建记录，状态为"出口车型不匹配"
                    qCWarning(logData) << QString("出口车型不匹配 - 指令车型:%1, 实际车型:%2, 生产线:%3")
                                       .arg(modelName).arg(actualModelName).arg(lineName);
                    
                    // 创建记录
                    DataModel::TrayRecord mismatchRecord;
                    mismatchRecord.recordTime = QDateTime::currentDateTime();
                    mismatchRecord.lineName = lineName;
                    mismatchRecord.position = "出口";
                    mismatchRecord.trayType = "满托盘";
                    mismatchRecord.modelType = modelName;  // 使用指令车型
                    mismatchRecord.operation = "物品取出";
                    
                    // 设置状态为"出口车型不匹配"
                    QString statusKey = QString("%1|%2|%3")
                                      .arg(mismatchRecord.recordTime.toString("yyyy-MM-dd hh:mm:ss"))
                                      .arg(mismatchRecord.modelType)
                                      .arg(mismatchRecord.operation);
                    m_ed2RecordStatusMap[statusKey] = "出口车型不匹配";
                    if (lineName == "ED2生产线") {
                        m_ed2ExitStatus = "出口车型不匹配";
                        m_dataModel->addRecord(mismatchRecord);
                    } else {
                        m_ed3ExitStatus = "出口车型不匹配";
                        m_dataModelED3->addRecord(mismatchRecord);
                    }
                    
                    qCInfo(logData) << QString("已添加出口车型不匹配记录 - 指令车型: %1, 实际车型: %2, 生产线: %3")
                                   .arg(modelName).arg(actualModelName).arg(lineName);
                    
                    // 保存位置数据到数据库
                    if (lineName == "ED2生产线") {
                        savePositionDataToDatabase();
                    } else {
                        saveED3PositionDataToDatabase();
                    }
                    
                    // 弹窗提示
                    QString message = QString("出口车型不匹配！\n\n指令车型: %1\n实际车型: %2\n生产线: %3\n\n已记录到数据表中，状态为'出口车型不匹配'。").arg(modelName).arg(actualModelName).arg(lineName);
                    QMessageBox::warning(this, "出口车型不匹配", message);
                } else {
                    // 没有找到正常状态的车型，弹窗提示
                    QString message = QString("出口操作失败！\n\n未找到匹配的车型。\n\n车型代码: %1\n车型名称: %2\n\n请检查生产线上的车型是否正确。").arg(modelCode).arg(modelName);
                    QMessageBox::warning(this, "出口操作失败", message);
                    qCWarning(logData) << QString("出口操作失败 - 未找到匹配的车型，车型代码:%1, 车型名称:%2").arg(modelCode).arg(modelName);
                }
            }
        } else {
            // 车型未绑定，弹窗提示
            QString message = QString("车型代码未绑定！\n\n车型代码: %1 (十进制)\n请先在车型管理中添加此车型代码").arg(value3);
            QMessageBox::warning(this, "车型未绑定", message);
            qCWarning(logData) << QString("出口操作 - 车型代码未绑定，代码: %1").arg(value3);
        }
        
        // 出口操作时不处理入口操作
        return;
    }
    
    // 处理满托送出操作（状态1为0x04）
    if (status1 == 0x04) {
        qCInfo(logData) << "检测到出口操作（满托送出），查找匹配的车型";
        
        // 获取车型代码（value1是满托盘相关的车型代码）
        QString modelCode = QString::number(value1);
        
        // 检查车型代码是否绑定
        if (m_modelManager->hasModel(modelCode)) {
            // 车型已绑定，获取车型信息
            ModelManager::ModelInfo modelInfo = m_modelManager->getModelInfo(modelCode);
            QString modelName = modelInfo.name;
            
            qCInfo(logData) << QString("出口操作（满托送出）- 车型代码:%1, 车型名称:%2").arg(modelCode).arg(modelName);
            
            // 从ED2和ED3可视化界面查找并取出匹配的车型
            bool ed2Removed = ui->ed2LineWidget->removeDataAtExitWithModelMatch(modelName);
            bool ed3Removed = ui->ed3LineWidget->removeDataAtExitWithModelMatch(modelName);
            
            if (ed2Removed || ed3Removed) {
                qCInfo(logData) << QString("车型%1已从出口取出").arg(modelName);
                
                // 创建ED2和ED3的记录
                DataModel::TrayRecord record1;
                record1.recordTime = QDateTime::fromString(timestamp, "yyyy-MM-dd hh:mm:ss");
                record1.lineName = "ED2生产线";
                record1.position = "出口";
                record1.trayType = "满托盘";
                record1.modelType = modelName;
                record1.operation = "满托送出";
                
                DataModel::TrayRecord record1ED3;
                record1ED3.recordTime = QDateTime::fromString(timestamp, "yyyy-MM-dd hh:mm:ss");
                record1ED3.lineName = "ED3生产线";
                record1ED3.position = "出口";
                record1ED3.trayType = "满托盘";
                record1ED3.modelType = modelName;
                record1ED3.operation = "满托送出";
                
                // 同时添加到ED2和ED3数据模型
                m_dataModel->addRecord(record1);
                m_dataModelED3->addRecord(record1ED3);
                
                qCInfo(logData) << QString("已添加满托送出记录 - ED2和ED3 - 车型: %1").arg(modelName);
                
                // 更新库区管理数据（取出时增加数量和实托盘）
                updateWarehouseOnExit(modelName, 1);  // 满托送出，1个托盘
            } else {
                // 匹配失败，检查是否有正常状态的车型（但不匹配）
                // 从ED2和ED3可视化界面获取位置数据，查找第一个正常状态的车型
                QList<PositionData> ed2Positions = ui->ed2LineWidget->getPositionData();
                QList<PositionData> ed3Positions = ui->ed3LineWidget->getPositionData();
                
                QString actualModelName = "";
                QString lineName = "";
                int quantity = 0;
                
                // 查找ED2中第一个正常状态的车型
                for (const PositionData &pos : ed2Positions) {
                    if (!pos.isEmpty && pos.status == "正常") {
                        actualModelName = pos.modelType;
                        lineName = "ED2生产线";
                        quantity = pos.quantity;
                        break;
                    }
                }
                
                // 如果ED2没找到，查找ED3
                if (actualModelName.isEmpty()) {
                    for (const PositionData &pos : ed3Positions) {
                        if (!pos.isEmpty && pos.status == "正常") {
                            actualModelName = pos.modelType;
                            lineName = "ED3生产线";
                            quantity = pos.quantity;
                            break;
                        }
                    }
                }
                
                if (!actualModelName.isEmpty()) {
                    // 找到了正常状态的车型，但不匹配，创建记录，状态为"出口车型不匹配"
                    qCWarning(logData) << QString("出口车型不匹配（满托送出） - 指令车型:%1, 实际车型:%2, 生产线:%3")
                                       .arg(modelName).arg(actualModelName).arg(lineName);
                    
                    // 创建记录
                    DataModel::TrayRecord mismatchRecord;
                    mismatchRecord.recordTime = QDateTime::fromString(timestamp, "yyyy-MM-dd hh:mm:ss");
                    mismatchRecord.lineName = lineName;
                    mismatchRecord.position = "出口";
                    mismatchRecord.trayType = "满托盘";
                    mismatchRecord.modelType = modelName;  // 使用指令车型
                    mismatchRecord.operation = "满托送出";
                    
                    // 设置状态为"出口车型不匹配"
                    QString statusKey = QString("%1|%2|%3")
                                      .arg(mismatchRecord.recordTime.toString("yyyy-MM-dd hh:mm:ss"))
                                      .arg(mismatchRecord.modelType)
                                      .arg(mismatchRecord.operation);
                    if (lineName == "ED2生产线") {
                        m_ed2RecordStatusMap[statusKey] = "出口车型不匹配";
                        m_ed2ExitStatus = "出口车型不匹配";
                        m_dataModel->addRecord(mismatchRecord);
                    } else {
                        m_ed3RecordStatusMap[statusKey] = "出口车型不匹配";
                        m_ed3ExitStatus = "出口车型不匹配";
                        m_dataModelED3->addRecord(mismatchRecord);
                    }
                    
                    qCInfo(logData) << QString("已添加出口车型不匹配记录（满托送出） - 指令车型: %1, 实际车型: %2, 生产线: %3")
                                   .arg(modelName).arg(actualModelName).arg(lineName);
                    
                    // 保存位置数据到数据库
                    if (lineName == "ED2生产线") {
                        savePositionDataToDatabase();
                    } else {
                        saveED3PositionDataToDatabase();
                    }
                    
                    // 弹窗提示
                    QString message = QString("出口车型不匹配！\n\n指令车型: %1\n实际车型: %2\n生产线: %3\n\n已记录到数据表中，状态为'出口车型不匹配'。").arg(modelName).arg(actualModelName).arg(lineName);
                    QMessageBox::warning(this, "出口车型不匹配", message);
                } else {
                    // 没有找到正常状态的车型，弹窗提示
                    QString message = QString("出口操作失败！\n\n未找到匹配的车型。\n\n车型代码: %1\n车型名称: %2\n\n请检查生产线上的车型是否正确。").arg(modelCode).arg(modelName);
                    QMessageBox::warning(this, "出口操作失败", message);
                    qCWarning(logData) << QString("出口操作失败 - 未找到匹配的车型，车型代码:%1, 车型名称:%2").arg(modelCode).arg(modelName);
                }
            }
        } else {
            // 车型未绑定，弹窗提示
            QString message = QString("车型代码未绑定！\n\n车型代码: %1 (十进制)\n请先在车型管理中添加此车型代码").arg(value1);
            QMessageBox::warning(this, "车型未绑定", message);
            qCWarning(logData) << QString("出口操作（满托送出）- 车型代码未绑定，代码: %1").arg(value1);
        }
        
        // 满托送出操作时不处理入口操作
        return;
    }
    
    // 处理状态1的数据（满托盘相关，但不包括0x04，因为0x04已经在上面处理了）
    if (status1 != 0x00 && status1 != 0x04) {
        QString statusDesc1;
        QString trayType1;
        QString position1;
        
        switch (status1) {
            case 0x01:
                statusDesc1 = "满托送入";
                trayType1 = "满托盘";
                position1 = "入口";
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
                    
                    // 更新库区管理：ED线+1（每个ED线进入一次）
                    updateWarehouseOnEntry(modelInfo.name);
                    
                    // 保存位置数据到数据库
                    savePositionDataToDatabase();
                    saveED3PositionDataToDatabase();
                    
                    // 更新统计表格（入口时ED线数量增加）
                    updateED2StatisticsTable();
                    updateED3StatisticsTable();
                    
                    // 检查出口位置是否异常，如果是则立即取出
                    checkAndRemoveAbnormalExit("ED2");
                    checkAndRemoveAbnormalExit("ED3");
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
                    
                    // 更新统计表格（入口时ED线数量增加）
                    updateED2StatisticsTable();
                    updateED3StatisticsTable();
                    
                    // 检查出口位置是否异常，如果是则立即取出
                    checkAndRemoveAbnormalExit("ED2");
                    checkAndRemoveAbnormalExit("ED3");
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
        modelInfo.assemblyNumber = model.assemblyNumber;
        modelInfo.code = model.code;
        modelInfo.name = model.name;
        modelInfo.quantity = model.quantity;
        modelInfo.color = model.color;
        
        m_modelManager->addModel(modelInfo.code, modelInfo.name, modelInfo.quantity, modelInfo.color,
                                 modelInfo.assemblyNumber);
        addModelTableRow(modelInfo);
    }
    
    // 加载数据记录，分别从ED2和ED3的表加载（只加载当前班次的记录）
    // 获取当前班次的时间范围
    QDateTime shiftStart, shiftEnd;
    getCurrentShiftTimeRange(shiftStart, shiftEnd);
    
    // 加载ED2数据记录（只加载当前班次）
    QList<TrayRecord> ed2Records = m_database->loadTrayRecordsByTimeRange(shiftStart, shiftEnd, "ED2");
    m_ed2RecordStatusMap.clear();  // 清空状态映射
    for (const TrayRecord &record : ed2Records) {
        DataModel::TrayRecord trayRecord;
        trayRecord.recordTime = record.recordTime;
        trayRecord.lineName = record.lineName;
        trayRecord.position = record.position;
        trayRecord.trayType = record.trayType;
        trayRecord.modelType = record.modelType;
        trayRecord.operation = record.operation;
        
        // 保存状态到映射中（使用记录时间+车型+操作作为key）
        QString statusKey = QString("%1|%2|%3")
                           .arg(record.recordTime.toString("yyyy-MM-dd hh:mm:ss"))
                           .arg(record.modelType)
                           .arg(record.operation);
        m_ed2RecordStatusMap[statusKey] = record.status;
        
        m_dataModel->addRecord(trayRecord);
    }
    
    // 加载ED3数据记录（只加载当前班次）
    QList<TrayRecord> ed3Records = m_database->loadTrayRecordsByTimeRange(shiftStart, shiftEnd, "ED3");
    m_ed3RecordStatusMap.clear();  // 清空状态映射
    for (const TrayRecord &record : ed3Records) {
        DataModel::TrayRecord trayRecord;
        trayRecord.recordTime = record.recordTime;
        trayRecord.lineName = record.lineName;
        trayRecord.position = record.position;
        trayRecord.trayType = record.trayType;
        trayRecord.modelType = record.modelType;
        trayRecord.operation = record.operation;
        
        // 保存状态到映射中（使用记录时间+车型+操作作为key）
        QString statusKey = QString("%1|%2|%3")
                           .arg(record.recordTime.toString("yyyy-MM-dd hh:mm:ss"))
                           .arg(record.modelType)
                           .arg(record.operation);
        m_ed3RecordStatusMap[statusKey] = record.status;
        
        m_dataModelED3->addRecord(trayRecord);
    }
    
    // 加载位置数据
    loadPositionDataFromDatabase();
    loadED3PositionDataFromDatabase();
    
    // 加载TCP配置
    loadTcpConfigFromDatabase();
    
    // 加载服务端配置
    loadServerConfigFromDatabase();
    
    // 加载班次时间设置
    loadShiftSettings();
    
    // 加载库区数据
    loadWarehouseAreasFromDatabase();
    
    // 加载密码
    loadPasswordFromDatabase();
    
    // 加载AGT滑槽记录
    loadAgtSlotRecordsFromDatabase();
    
    // 加载总装记录
    loadAssemblyRecordsFromDatabase();
    
    // 重置加载数据标志
    m_isLoadingData = false;
    
    // 更新ED2统计表格（数据加载完成后）
    updateED2StatisticsTable();
    
    // 更新ED3统计表格（数据加载完成后）
    updateED3StatisticsTable();
    
    qCInfo(logData) << "数据加载完成";
}

void MainWindow::saveDataToDatabase()
{
    qCInfo(logData) << "保存数据到数据库";
    
    // 保存位置数据
    savePositionDataToDatabase();
    saveED3PositionDataToDatabase();
    
    // 保存PLC/系统设置（从当前界面读取并写入，避免退出时被默认值覆盖）
    saveTcpConfigToDatabase();
    saveServerConfigToDatabase();
    saveShiftSettingsToDatabase();
    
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
    
    // 判断状态 - 如果是手动操作，需要从位置数据中获取状态
    if (record.operation.contains("手动")) {
        // 从位置数据中查找对应位置的状态
        QString lineNameForPos = record.lineName.contains("ED3") ? "ED3" : "ED2";
        QList<PositionData> positionData = m_database->loadPositionData(lineNameForPos);
        QString positionStr = record.position;
        // 提取位置编号
        int pos = -1;
        if (positionStr.contains("位置")) {
            QString numStr = positionStr.mid(2);  // 去掉"位置"前缀
            pos = numStr.toInt();
        }
        
        if (pos >= 0) {
            for (const PositionData &posData : positionData) {
                if (posData.position == pos && !posData.isEmpty) {
                    status = posData.status.isEmpty() ? "正常" : posData.status;
                    break;
                }
            }
        }
        
        if (status.isEmpty()) {
            status = "正常";  // 默认状态
        }
    } else if (record.operation.contains("送入") || record.operation.contains("投入")) {
        status = "进入";
    } else if (record.operation.contains("送出") || record.operation.contains("取出")) {
        // 取出操作：检查是否有保存的异常状态
        // 优先使用保存的取出状态（从onED2DataExitedWithStatus或onED3DataExitedWithStatus中保存）
        QString lineNameForExit = record.lineName.contains("ED3") ? "ED3" : "ED2";
        if (lineNameForExit == "ED2" && !m_ed2ExitStatus.isEmpty()) {
            // 使用保存的状态（可能是"异常"或"取出"）
            status = m_ed2ExitStatus;
            // 使用后立即清除，避免影响下一个记录
            // 注意：removeDataAtExitWithModelMatch可能会连续发出多个信号（先异常，后正常）
            // 每个信号都会设置m_ed2ExitStatus，所以必须在每个记录保存后立即清除
            m_ed2ExitStatus = "";
        } else if (lineNameForExit == "ED3" && !m_ed3ExitStatus.isEmpty()) {
            // 使用保存的状态（可能是"异常"或"取出"）
            status = m_ed3ExitStatus;
            // 使用后立即清除，避免影响下一个记录
            m_ed3ExitStatus = "";
        } else {
            // 如果没有保存的状态，默认保存"取出"
            status = "取出";
        }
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
        qCInfo(logData) << QString("%1数据记录已保存到数据库 - 状态:%2").arg(lineName).arg(status);
        
        // 更新状态映射，确保新记录的状态也能正确显示
        // 注意：必须在保存到数据库后立即更新映射，这样addTableRow中的查询就能找到正确的状态
        QString statusKey = QString("%1|%2|%3")
                           .arg(record.recordTime.toString("yyyy-MM-dd hh:mm:ss"))
                           .arg(record.modelType)
                           .arg(record.operation);
        if (lineName == "ED2") {
            m_ed2RecordStatusMap[statusKey] = status;
        } else {
            m_ed3RecordStatusMap[statusKey] = status;
        }
    } else {
        qCWarning(logData) << QString("%1数据记录保存失败").arg(lineName);
    }
}

void MainWindow::saveModelInfoToDatabase(const ModelManager::ModelInfo &model)
{
    ModelInfo dbModel;
    dbModel.assemblyNumber = model.assemblyNumber;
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
    
    // 获取ED2LineWidget的位置数据（包含状态信息）
    QList<PositionData> positionData = ui->ed2LineWidget->getPositionData();
    qCInfo(logData) << QString("获取到%1个ED2位置数据").arg(positionData.size());
    
    // 增量更新：只更新有数据的位置，清空空位置
    int savedCount = 0;
    int deletedCount = 0;
    for (const PositionData &data : positionData) {
        if (!data.isEmpty) {
            // 保存或更新有数据的位置（包含状态信息）
            if (m_database->savePositionData(data, data.position, "ED2")) {
                qCInfo(logData) << QString("保存ED2位置%1数据 - 车型:%2, 数量:%3, 状态:%4")
                               .arg(data.position).arg(data.modelType).arg(data.quantity).arg(data.status);
                savedCount++;
            } else {
                qCWarning(logData) << QString("保存ED2位置%1数据失败").arg(data.position);
            }
        } else {
            // 清空空位置的数据
            if (m_database->deletePositionData(data.position, "ED2")) {
                deletedCount++;
            }
        }
    }
    
    qCInfo(logData) << QString("ED2位置数据保存完成 - 更新%1个位置，清空%2个位置").arg(savedCount).arg(deletedCount);
}

void MainWindow::saveED3PositionDataToDatabase()
{
    qCInfo(logData) << "保存ED3位置数据到数据库";
    
    // 获取ED3LineWidget的位置数据（包含状态信息）
    QList<PositionData> positionData = ui->ed3LineWidget->getPositionData();
    qCInfo(logData) << QString("获取到%1个ED3位置数据").arg(positionData.size());
    
    // 增量更新：只更新有数据的位置，清空空位置
    int savedCount = 0;
    int deletedCount = 0;
    for (const PositionData &data : positionData) {
        if (!data.isEmpty) {
            // 保存或更新有数据的位置（包含状态信息）
            if (m_database->savePositionData(data, data.position, "ED3")) {
                qCInfo(logData) << QString("保存ED3位置%1数据 - 车型:%2, 数量:%3, 状态:%4")
                               .arg(data.position).arg(data.modelType).arg(data.quantity).arg(data.status);
                savedCount++;
            } else {
                qCWarning(logData) << QString("保存ED3位置%1数据失败").arg(data.position);
            }
        } else {
            // 清空空位置的数据
            if (m_database->deletePositionData(data.position, "ED3")) {
                deletedCount++;
            }
        }
    }
    
    qCInfo(logData) << QString("ED3位置数据保存完成 - 更新%1个位置，清空%2个位置").arg(savedCount).arg(deletedCount);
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
    
    // 从PLC通讯设置界面读取当前配置，避免关闭时用错误值覆盖用户已保存的配置
    TcpConfig config;
    config.serverHost = ui->lineEdit_server_ip->text().trimmed();
    config.serverPort = ui->spinBox_server_port->value();
    config.heartbeatInterval = 30000;
    config.reconnectInterval = 5000;
    config.autoReconnect = true;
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
    
    // 设置重连配置
    m_tcpWorkerThread->setReconnectConfig(config.autoReconnect, config.reconnectInterval);
    
    // 自动连接TCP（如果配置有效）
    if (!config.serverHost.isEmpty() && config.serverPort > 0) {
        qCInfo(logData) << "检测到有效TCP配置，尝试自动连接";
        
        // 延迟1秒后自动连接，确保UI完全初始化
        QTimer::singleShot(1000, this, [this, config]() {
            qCInfo(logData) << QString("自动连接TCP服务器: %1:%2").arg(config.serverHost).arg(config.serverPort);
            m_tcpWorkerThread->connectToServer(config.serverHost, config.serverPort);
        });
    } else {
        qCInfo(logData) << "未找到有效TCP配置，跳过自动连接";
    }
    
    qCInfo(logData) << "TCP配置加载完成";
}

void MainWindow::saveServerConfigToDatabase()
{
    qCInfo(logData) << "保存服务端配置到数据库";
    
    ServerConfig config = m_database->loadServerConfig();
    config.serverHost = ui->lineEdit_server_ip_address->text().trimmed();
    config.serverPort = ui->spinBox_server_port_number->value();
    
    if (m_database->saveServerConfig(config)) {
        qCInfo(logData) << "服务端配置已保存到数据库";
    } else {
        qCWarning(logData) << "服务端配置保存失败";
    }
}

void MainWindow::saveShiftSettingsToDatabase()
{
    qCInfo(logData) << "保存班次时间设置到数据库（退出时从当前UI写入）";
    
    QTime dayShiftStart = ui->timeEdit_day_shift_start->time();
    QTime dayShiftEnd = ui->timeEdit_day_shift_end->time();
    QTime nightShiftStart = ui->timeEdit_night_shift_start->time();
    QTime nightShiftEnd = ui->timeEdit_night_shift_end->time();
    
    bool ok = true;
    ok &= m_database->saveSystemConfig("day_shift_start", dayShiftStart.toString("HH:mm"));
    ok &= m_database->saveSystemConfig("day_shift_end", dayShiftEnd.toString("HH:mm"));
    ok &= m_database->saveSystemConfig("night_shift_start", nightShiftStart.toString("HH:mm"));
    ok &= m_database->saveSystemConfig("night_shift_end", nightShiftEnd.toString("HH:mm"));
    
    if (ok) {
        qCInfo(logData) << "班次时间设置已保存到数据库";
    } else {
        qCWarning(logData) << "班次时间设置保存失败";
    }
}

void MainWindow::loadServerConfigFromDatabase()
{
    qCInfo(logData) << "从数据库加载服务端配置";
    
    ServerConfig config = m_database->loadServerConfig();
    
    // 应用服务端配置到UI
    if (!config.serverHost.isEmpty()) {
        ui->lineEdit_server_ip_address->setText(config.serverHost);
    }
    if (config.serverPort > 0) {
        ui->spinBox_server_port_number->setValue(config.serverPort);
    }
    
    // 设置服务端自动重连
    m_serverTcpWorkerThread->setReconnectConfig(config.autoReconnect, config.reconnectInterval);
    
    // 自动连接服务端（如果配置有效）
    if (!config.serverHost.isEmpty() && config.serverPort > 0) {
        qCInfo(logData) << "检测到有效服务端配置，尝试自动连接";
        QTimer::singleShot(1000, this, [this, config]() {
            qCInfo(logData) << QString("自动连接服务端: %1:%2").arg(config.serverHost).arg(config.serverPort);
            m_serverTcpWorkerThread->connectToServer(config.serverHost, config.serverPort);
        });
    } else {
        qCInfo(logData) << "未找到有效服务端配置，跳过自动连接";
    }
    
    qCInfo(logData) << "服务端配置加载完成";
}

void MainWindow::saveDatabaseConfigToFile(const QString &hostName, int port, const QString &databaseName, const QString &userName, const QString &password)
{
    const QString configPath = configFilePath();
    
    qCInfo(logData) << QString("保存数据库配置到文件: %1").arg(configPath);
    
    // 使用QSettings保存配置
    QSettings settings(configPath, QSettings::IniFormat);
    settings.beginGroup("Database");
    settings.setValue("hostName", hostName);
    settings.setValue("port", port);
    settings.setValue("databaseName", databaseName);
    settings.setValue("userName", userName);
    settings.setValue("password", password);  // 注意：密码以明文保存，实际项目中应该加密
    settings.endGroup();
    
    settings.sync();
    
    if (settings.status() == QSettings::NoError) {
        qCInfo(logData) << "数据库配置已成功保存到配置文件";
    } else {
        qCWarning(logData) << "数据库配置保存失败";
    }
}

void MainWindow::loadDatabaseConfigFromFile()
{
    const QString configPath = configFilePath();
    
    qCInfo(logData) << QString("从配置文件加载数据库配置: %1").arg(configPath);
    
    // 检查配置文件是否存在
    if (!QFile::exists(configPath)) {
        qCInfo(logData) << "配置文件不存在，使用默认数据库配置并创建配置文件";
        // 使用默认配置填充UI
        DatabaseConfig defaultConfig;
        ui->lineEdit_db_host->setText(defaultConfig.hostName);
        ui->spinBox_db_port->setValue(defaultConfig.port);
        ui->lineEdit_db_name->setText(defaultConfig.databaseName);
        ui->lineEdit_db_user->setText(defaultConfig.userName);
        ui->lineEdit_db_password->setText(defaultConfig.password);
        
        // 自动创建配置文件（使用默认配置）
        saveDatabaseConfigToFile(
            defaultConfig.hostName,
            defaultConfig.port,
            defaultConfig.databaseName,
            defaultConfig.userName,
            defaultConfig.password
        );
        qCInfo(logData) << "已自动创建配置文件，使用默认配置";
        return;
    }
    
    // 使用QSettings读取配置
    QSettings settings(configPath, QSettings::IniFormat);
    settings.beginGroup("Database");
    
    QString hostName = settings.value("hostName", "localhost").toString();
    int port = settings.value("port", 3306).toInt();
    QString databaseName = settings.value("databaseName", "edproject").toString();
    QString userName = settings.value("userName", "edproject_user1").toString();
    QString password = settings.value("password", "123456").toString();
    
    settings.endGroup();
    
    // 更新UI
    ui->lineEdit_db_host->setText(hostName);
    ui->spinBox_db_port->setValue(port);
    ui->lineEdit_db_name->setText(databaseName);
    ui->lineEdit_db_user->setText(userName);
    ui->lineEdit_db_password->setText(password);
    
    // 更新Database类的配置
    DatabaseConfig config;
    config.hostName = hostName;
    config.port = port;
    config.databaseName = databaseName;
    config.userName = userName;
    config.password = password;
    m_database->setConfig(config);
    
    qCInfo(logData) << QString("数据库配置已加载 - 主机:%1, 端口:%2, 数据库:%3, 用户:%4")
                    .arg(hostName).arg(port).arg(databaseName).arg(userName);
}

// 处理ED2位置双击
void MainWindow::onED2PositionDoubleClicked(int position)
{
    qCInfo(logData) << QString("ED2位置%1被双击，打开编辑对话框").arg(position);
    
    // 从数据库直接加载该位置的数据（包含status）
    QList<PositionData> allPositions = m_database->loadPositionData("ED2");
    PositionData currentData;
    bool isNewPosition = true;  // 标记是否是新位置（空白位置）
    
    for (const PositionData &pos : allPositions) {
        if (pos.position == position && !pos.isEmpty) {
            currentData = pos;
            isNewPosition = false;
            break;
        }
    }
    
    // 如果数据库中没有，从可视化界面获取
    if (isNewPosition) {
        QList<PositionData> positionData = ui->ed2LineWidget->getPositionData();
        if (position >= 0 && position < positionData.size() && !positionData[position].isEmpty) {
            currentData = positionData[position];
            isNewPosition = false;
        }
    }
    
    // 创建编辑对话框
    PositionEditDialog dialog(this);
    
    // 获取所有车型名称
    QStringList modelNames;
    QList<ModelManager::ModelInfo> models = m_modelManager->getAllModels();
    if (models.isEmpty()) {
        QMessageBox::warning(this, "提示", "请先在车型管理中添加车型！");
        return;
    }
    
    for (const auto &model : models) {
        modelNames.append(model.name);
    }
    dialog.setModelNames(modelNames);
    
    // 如果是新位置，不设置当前值；如果是已有位置，设置当前值
    if (!isNewPosition) {
        dialog.setCurrentModelName(currentData.modelType);
        dialog.setCurrentStatus(currentData.status.isEmpty() ? "正常" : currentData.status);
        // 设置是否空托盘+1（从数据库加载的数据中获取）
        dialog.setAddEmptyTray(currentData.addEmptyTray);
    } else {
        dialog.setCurrentStatus("正常");  // 新位置默认状态为"正常"
        dialog.setAddEmptyTray(false);  // 默认为否
    }
    
    // 显示对话框
    if (dialog.exec() == QDialog::Accepted) {
        // 检查是否选择了清空
        if (dialog.isClearSelected()) {
            // 清空位置数据
            if (!isNewPosition) {
                // 更新库区管理：减少旧车型的ED线数量
                QString oldModelName = currentData.modelType;
                if (!oldModelName.isEmpty()) {
                    updateWarehouseEdLine(oldModelName, -1);
                }
                
                // 清空可视化界面
                ui->ed2LineWidget->clearPositionData(position);
                
                // 删除数据库中的位置数据
                if (m_database->deletePositionData(position, "ED2")) {
                    qCInfo(logData) << QString("ED2位置%1数据已从数据库删除").arg(position);
                } else {
                    qCWarning(logData) << QString("ED2位置%1数据删除失败").arg(position);
                }
                
                // 左边可视化变化与右边表格记录无关，不删除表格记录
                
                statusBar()->showMessage(QString("ED2位置%1已清空").arg(position));
                
                // 更新ED2统计表格（清空车型后ED线数量需要更新）
                updateED2StatisticsTable();
                
                // 检查出口位置（位置0）是否异常，如果是则立即取出
                checkAndRemoveAbnormalExit("ED2");
            } else {
                QMessageBox::information(this, "提示", "该位置本来就是空的！");
            }
            return;
        }
        
        QString newModelName = dialog.getSelectedModelName();
        QString newStatus = dialog.getSelectedStatus();
        bool addEmptyTray = dialog.getAddEmptyTray();
        
        // 查找新车型的信息
        ModelManager::ModelInfo newModelInfo;
        bool foundModel = false;
        for (const auto &model : models) {
            if (model.name == newModelName) {
                newModelInfo = model;
                foundModel = true;
                break;
            }
        }
        
        if (!foundModel) {
            QMessageBox::warning(this, "错误", "未找到选中的车型信息！");
            return;
        }
        
        // 更新库区管理：如果原来有车型，减少旧车型的ED线数量；增加新车型的ED线数量
        if (!isNewPosition) {
            QString oldModelName = currentData.modelType;
            if (!oldModelName.isEmpty() && oldModelName != newModelName) {
                // 旧车型和新车型不同，需要更新库区
                updateWarehouseEdLine(oldModelName, -1);  // 减少旧车型的ED线
            }
        }
        // 增加新车型的ED线数量（如果是从空位置添加，或者车型改变了）
        if (isNewPosition || currentData.modelType != newModelName) {
            updateWarehouseEdLine(newModelName, 1);  // 增加新车型的ED线
        }
        
        // 更新可视化界面（包含addEmptyTray标志）
        ui->ed2LineWidget->updatePositionData(position, newModelName, newModelInfo.quantity, newModelInfo.color, newStatus, addEmptyTray);
        
        // 更新或新增数据库位置数据
        PositionData updatedData;
        updatedData.position = position;
        updatedData.modelType = newModelName;
        updatedData.quantity = newModelInfo.quantity;
        updatedData.color = newModelInfo.color;
        updatedData.isEmpty = false;
        updatedData.status = newStatus;
        updatedData.addEmptyTray = addEmptyTray;
        
        if (m_database->savePositionData(updatedData, position, "ED2")) {
            qCInfo(logData) << QString("ED2位置%1数据已保存到数据库").arg(position);
        } else {
            qCWarning(logData) << QString("ED2位置%1数据保存失败").arg(position);
        }
        
        // 左边可视化变化与右边表格记录无关，不更新表格记录
        
        statusBar()->showMessage(QString("ED2位置%1已更新 - 车型:%2, 状态:%3")
                                .arg(position)
                                .arg(newModelName)
                                .arg(newStatus));
        
        // 更新ED2统计表格（添加或修改车型后ED线数量需要更新）
        updateED2StatisticsTable();
        
        // 检查出口位置（位置0）是否异常，如果是则立即取出
        checkAndRemoveAbnormalExit("ED2");
    }
}

// 处理ED3位置双击
void MainWindow::onED3PositionDoubleClicked(int position)
{
    qCInfo(logData) << QString("ED3位置%1被双击，打开编辑对话框").arg(position);
    
    // 从数据库直接加载该位置的数据（包含status）
    QList<PositionData> allPositions = m_database->loadPositionData("ED3");
    PositionData currentData;
    bool isNewPosition = true;  // 标记是否是新位置（空白位置）
    
    for (const PositionData &pos : allPositions) {
        if (pos.position == position && !pos.isEmpty) {
            currentData = pos;
            isNewPosition = false;
            break;
        }
    }
    
    // 如果数据库中没有，从可视化界面获取
    if (isNewPosition) {
        QList<PositionData> positionData = ui->ed3LineWidget->getPositionData();
        if (position >= 0 && position < positionData.size() && !positionData[position].isEmpty) {
            currentData = positionData[position];
            isNewPosition = false;
        }
    }
    
    // 创建编辑对话框
    PositionEditDialog dialog(this);
    
    // 获取所有车型名称
    QStringList modelNames;
    QList<ModelManager::ModelInfo> models = m_modelManager->getAllModels();
    if (models.isEmpty()) {
        QMessageBox::warning(this, "提示", "请先在车型管理中添加车型！");
        return;
    }
    
    for (const auto &model : models) {
        modelNames.append(model.name);
    }
    dialog.setModelNames(modelNames);
    
    // 如果是新位置，不设置当前值；如果是已有位置，设置当前值
    if (!isNewPosition) {
        dialog.setCurrentModelName(currentData.modelType);
        dialog.setCurrentStatus(currentData.status.isEmpty() ? "正常" : currentData.status);
        // 设置是否空托盘+1（从数据库加载的数据中获取）
        dialog.setAddEmptyTray(currentData.addEmptyTray);
    } else {
        dialog.setCurrentStatus("正常");  // 新位置默认状态为"正常"
        dialog.setAddEmptyTray(false);  // 默认为否
    }
    
    // 显示对话框
    if (dialog.exec() == QDialog::Accepted) {
        // 检查是否选择了清空
        if (dialog.isClearSelected()) {
            // 清空位置数据
            if (!isNewPosition) {
                // 更新库区管理：减少旧车型的ED线数量
                QString oldModelName = currentData.modelType;
                if (!oldModelName.isEmpty()) {
                    updateWarehouseEdLine(oldModelName, -1);
                }
                
                // 清空可视化界面
                ui->ed3LineWidget->clearPositionData(position);
                
                // 删除数据库中的位置数据
                if (m_database->deletePositionData(position, "ED3")) {
                    qCInfo(logData) << QString("ED3位置%1数据已从数据库删除").arg(position);
                } else {
                    qCWarning(logData) << QString("ED3位置%1数据删除失败").arg(position);
                }
                
                // 左边可视化变化与右边表格记录无关，不删除表格记录
                
                statusBar()->showMessage(QString("ED3位置%1已清空").arg(position));
                
                // 更新ED3统计表格（清空车型后ED线数量需要更新）
                updateED3StatisticsTable();
                
                // 检查出口位置（位置0）是否异常，如果是则立即取出
                checkAndRemoveAbnormalExit("ED3");
            } else {
                QMessageBox::information(this, "提示", "该位置本来就是空的！");
            }
            return;
        }
        
        QString newModelName = dialog.getSelectedModelName();
        QString newStatus = dialog.getSelectedStatus();
        bool addEmptyTray = dialog.getAddEmptyTray();
        
        // 查找新车型的信息
        ModelManager::ModelInfo newModelInfo;
        bool foundModel = false;
        for (const auto &model : models) {
            if (model.name == newModelName) {
                newModelInfo = model;
                foundModel = true;
                break;
            }
        }
        
        if (!foundModel) {
            QMessageBox::warning(this, "错误", "未找到选中的车型信息！");
            return;
        }
        
        // 更新库区管理：根据状态变化更新ED线数量
        QString oldStatus = isNewPosition ? "" : (currentData.status.isEmpty() ? "正常" : currentData.status);
        
        if (!isNewPosition) {
            QString oldModelName = currentData.modelType;
            // 如果车型改变了，需要更新旧车型的ED线
            if (!oldModelName.isEmpty() && oldModelName != newModelName) {
                // 如果旧状态是"正常"，减少旧车型的ED线
                if (oldStatus == "正常") {
                    updateWarehouseEdLine(oldModelName, -1);  // 减少旧车型的ED线
                }
                // 如果旧状态是"异常"，不需要减少ED线（异常状态不计入ED线）
            }
        }
        
        // 更新新车型的ED线数量
        if (newStatus == "正常") {
            // 新状态是"正常"时，需要增加ED线
            if (isNewPosition) {
                // 从空位置添加，增加ED线
                updateWarehouseEdLine(newModelName, 1);
            } else if (currentData.modelType != newModelName) {
                // 车型改变了，增加新车型的ED线
                updateWarehouseEdLine(newModelName, 1);
            } else if (oldStatus == "异常") {
                // 车型没变，但从异常改为正常，需要增加ED线
                updateWarehouseEdLine(newModelName, 1);
            }
        } else if (newStatus == "异常") {
            // 新状态是"异常"时，不需要增加ED线
            // 但如果原来状态是"正常"，需要减少ED线
            if (!isNewPosition && oldStatus == "正常" && currentData.modelType == newModelName) {
                // 车型没变，但从正常改为异常，需要减少ED线
                updateWarehouseEdLine(newModelName, -1);
            }
        }
        
        // 更新可视化界面（包含addEmptyTray标志）
        ui->ed3LineWidget->updatePositionData(position, newModelName, newModelInfo.quantity, newModelInfo.color, newStatus, addEmptyTray);
        
        // 更新或新增数据库位置数据
        PositionData updatedData;
        updatedData.position = position;
        updatedData.modelType = newModelName;
        updatedData.quantity = newModelInfo.quantity;
        updatedData.color = newModelInfo.color;
        updatedData.isEmpty = false;
        updatedData.status = newStatus;
        updatedData.addEmptyTray = addEmptyTray;
        
        if (m_database->savePositionData(updatedData, position, "ED3")) {
            qCInfo(logData) << QString("ED3位置%1数据已保存到数据库").arg(position);
        } else {
            qCWarning(logData) << QString("ED3位置%1数据保存失败").arg(position);
        }
        
        // 左边可视化变化与右边表格记录无关，不更新表格记录
        
        statusBar()->showMessage(QString("ED3位置%1已更新 - 车型:%2, 状态:%3")
                                .arg(position)
                                .arg(newModelName)
                                .arg(newStatus));
        
        // 更新ED3统计表格（添加或修改车型后ED线数量需要更新）
        updateED3StatisticsTable();
        
        // 检查出口位置（位置0）是否异常，如果是则立即取出
        checkAndRemoveAbnormalExit("ED3");
    }
}

// 更新表格中对应位置的记录
void MainWindow::updateTableRecordForPosition(const QString &lineName, int position, const QString &oldModelName, 
                                              const QString &newModelName, const QString &modelCode, int quantity, const QString &status)
{
    QTableWidget *table = (lineName == "ED2") ? ui->tableWidget_data : ui->tableWidget_ed3_data;
    
    // 从数据模型中找到对应位置的记录
    DataModel *dataModel = (lineName == "ED2") ? m_dataModel : m_dataModelED3;
    QString positionStr = QString("位置%1").arg(position);
    
    // 从数据模型中查找匹配的记录（位置和旧车型名称）
    QList<DataModel::TrayRecord> allRecords = dataModel->getAllRecords();
    int matchingRecordIndex = -1;
    
    // 优先查找手动操作的记录
    for (int i = allRecords.size() - 1; i >= 0; --i) {
        const DataModel::TrayRecord &record = allRecords[i];
        // 匹配位置和旧车型名称，且是手动操作
        if ((record.position == positionStr || record.position.contains(QString::number(position))) 
            && record.modelType == oldModelName 
            && record.operation.contains("手动")) {
            matchingRecordIndex = i;
            break;
        }
    }
    
    // 如果没找到手动操作的记录，查找"送入"或"投入"操作的记录
    if (matchingRecordIndex < 0) {
        for (int i = allRecords.size() - 1; i >= 0; --i) {
            const DataModel::TrayRecord &record = allRecords[i];
            // 匹配位置和旧车型名称，且是送入/投入操作
            if ((record.position == positionStr || record.position == "入口" || record.position.contains(QString::number(position))) 
                && record.modelType == oldModelName 
                && (record.operation.contains("送入") || record.operation.contains("投入"))) {
                matchingRecordIndex = i;
                break;
            }
        }
    }
    
    // 如果找到了匹配的记录，在表格中找到对应的行
    if (matchingRecordIndex >= 0) {
        const DataModel::TrayRecord &matchingRecord = allRecords[matchingRecordIndex];
        
        // 在表格中查找匹配的记录（通过记录时间匹配，因为时间应该是唯一的）
        for (int row = table->rowCount() - 1; row >= 0; --row) {
            QTableWidgetItem *timeItem = table->item(row, 0);  // 记录时间列
            QTableWidgetItem *modelItem = table->item(row, 2);  // 车型名称列
            
            // 匹配记录时间和车型名称
            if (timeItem && modelItem 
                && timeItem->text() == matchingRecord.recordTime.toString("yyyy-MM-dd hh:mm:ss")
                && modelItem->text() == oldModelName) {
                // 更新车型代码
                QTableWidgetItem *codeItem = table->item(row, 1);
                if (codeItem) {
                    codeItem->setText(modelCode);
                }
                
                // 更新车型名称
                if (modelItem) {
                    modelItem->setText(newModelName);
                }
                
                // 更新数量
                QTableWidgetItem *quantityItem = table->item(row, 3);
                if (quantityItem) {
                    quantityItem->setText(QString::number(quantity));
                }
                
                // 更新状态
                QTableWidgetItem *statusItem = table->item(row, 4);
                if (statusItem) {
                    statusItem->setText(status);
                    // 如果状态为异常，设置为红色背景
                    if (status == "异常") {
                        statusItem->setBackground(QColor("#ff6b6b"));
                        statusItem->setForeground(QColor("white"));
                    } else {
                        // 正常状态：清除背景色和前景色，使用默认样式
                        statusItem->setBackground(QBrush());
                        statusItem->setForeground(QBrush());
                    }
                }
                
                qCInfo(logData) << QString("%1表格第%2行记录已更新 - 位置%3").arg(lineName).arg(row).arg(position);
                return;
            }
        }
    }
    
    // 如果没找到匹配的记录，尝试在表格中直接查找（通过车型名称和操作类型）
    // 这种情况适用于TCP进入的记录，位置可能是"入口"而不是"位置X"
    for (int row = table->rowCount() - 1; row >= 0; --row) {
        QTableWidgetItem *modelItem = table->item(row, 2);  // 车型名称列
        
        // 匹配车型名称
        if (modelItem && modelItem->text() == oldModelName) {
            // 检查是否是入口操作（可能是TCP进入的记录）
            // 对于入口位置（29），查找最近一条"进入"或"送入"的记录
            if (position == 29) {
                // 更新车型代码
                QTableWidgetItem *codeItem = table->item(row, 1);
                if (codeItem) {
                    codeItem->setText(modelCode);
                }
                
                // 更新车型名称
                if (modelItem) {
                    modelItem->setText(newModelName);
                }
                
                // 更新数量
                QTableWidgetItem *quantityItem = table->item(row, 3);
                if (quantityItem) {
                    quantityItem->setText(QString::number(quantity));
                }
                
                // 更新状态
                QTableWidgetItem *statusItem = table->item(row, 4);
                if (statusItem) {
                    statusItem->setText(status);
                    // 如果状态为异常，设置为红色背景
                    if (status == "异常") {
                        statusItem->setBackground(QColor("#ff6b6b"));
                        statusItem->setForeground(QColor("white"));
                    } else {
                        // 正常状态：清除背景色和前景色，使用默认样式
                        statusItem->setBackground(QBrush());
                        statusItem->setForeground(QBrush());
                    }
                }
                
                qCInfo(logData) << QString("%1表格第%2行记录已更新（通过直接查找入口记录） - 位置%3").arg(lineName).arg(row).arg(position);
                return;
            }
        }
    }
    
    // 如果还是没找到匹配的记录，记录警告
    qCWarning(logData) << QString("%1表格中未找到位置%2的旧记录（车型:%3）进行更新").arg(lineName).arg(position).arg(oldModelName);
}

// 更新表格中最新一条记录的状态
void MainWindow::updateTableRecordStatus(const QString &lineName, const QString &modelName, const QString &status)
{
    QTableWidget *table = (lineName == "ED2") ? ui->tableWidget_data : ui->tableWidget_ed3_data;
    
    // 查找表格中最新一条记录（最后一行）
    if (table->rowCount() > 0) {
        int lastRow = table->rowCount() - 1;
        QTableWidgetItem *modelItem = table->item(lastRow, 2);  // 车型名称列
        
        // 如果最后一条记录的车型名称匹配，更新状态
        if (modelItem && modelItem->text() == modelName) {
            QTableWidgetItem *statusItem = table->item(lastRow, 4);
            if (statusItem) {
                statusItem->setText(status);
                // 如果状态为异常，设置为红色背景
                if (status == "异常") {
                    statusItem->setBackground(QColor("#ff6b6b"));
                    statusItem->setForeground(QColor("white"));
                } else {
                    // 正常状态：清除背景色和前景色，使用默认样式
                    statusItem->setBackground(QBrush());
                    statusItem->setForeground(QBrush());
                }
                qCInfo(logData) << QString("%1表格最后一行记录状态已更新为:%2").arg(lineName).arg(status);
            }
        }
    }
}

// 更新数据库中的记录
void MainWindow::updateTrayRecordInDatabase(const QString &lineName, int position, const QString &oldModelName, 
                                            const QString &newModelName, const QString &modelCode, int quantity, const QString &status)
{
    // 从数据库加载记录，找到匹配的记录
    QList<TrayRecord> records = m_database->loadTrayRecords(lineName);
    
    // 查找匹配的记录（通过位置和旧车型名称）
    QString positionStr = QString("位置%1").arg(position);
    for (TrayRecord &record : records) {
        // 匹配位置和旧车型名称（优先匹配最近的手动操作记录）
        if ((record.position == positionStr || record.position.contains(QString::number(position))) 
            && record.modelType == oldModelName 
            && (record.operation.contains("手动") || record.operation.contains("送入") || record.operation.contains("投入"))) {
            
            // 更新记录
            record.modelType = newModelName;
            record.modelCode = modelCode;
            record.quantity = quantity;
            record.status = status;
            record.operation = "手动修改";
            record.recordTime = QDateTime::currentDateTime();
            
            // 保存到数据库
            if (m_database->updateTrayRecord(record.id, record, lineName)) {
                qCInfo(logData) << QString("%1数据库记录ID %2已更新").arg(lineName).arg(record.id);
            } else {
                qCWarning(logData) << QString("%1数据库记录ID %2更新失败").arg(lineName).arg(record.id);
            }
            
            return;
        }
    }
    
    // 如果没找到匹配的记录，记录警告
    qCWarning(logData) << QString("%1数据库中未找到位置%2的旧记录（车型:%3）").arg(lineName).arg(position).arg(oldModelName);
}

// 删除表格中对应位置的记录
void MainWindow::deleteTableRecordForPosition(const QString &lineName, int position, const QString &modelName)
{
    QTableWidget *table = (lineName == "ED2") ? ui->tableWidget_data : ui->tableWidget_ed3_data;
    
    // 从数据模型中找到对应位置的记录
    DataModel *dataModel = (lineName == "ED2") ? m_dataModel : m_dataModelED3;
    QString positionStr = QString("位置%1").arg(position);
    
    // 从数据模型中查找匹配的记录（位置和车型名称）
    QList<DataModel::TrayRecord> allRecords = dataModel->getAllRecords();
    int matchingRecordIndex = -1;
    for (int i = allRecords.size() - 1; i >= 0; --i) {
        const DataModel::TrayRecord &record = allRecords[i];
        // 匹配位置和车型名称，且是手动操作
        if ((record.position == positionStr || record.position.contains(QString::number(position))) 
            && record.modelType == modelName 
            && record.operation.contains("手动")) {
            matchingRecordIndex = i;
            break;
        }
    }
    
    // 如果找到了匹配的记录，在表格中找到对应的行
    if (matchingRecordIndex >= 0) {
        const DataModel::TrayRecord &matchingRecord = allRecords[matchingRecordIndex];
        
        // 在表格中查找匹配的记录（通过记录时间匹配）
        for (int row = table->rowCount() - 1; row >= 0; --row) {
            QTableWidgetItem *timeItem = table->item(row, 0);  // 记录时间列
            QTableWidgetItem *modelItem = table->item(row, 2);  // 车型名称列
            
            // 匹配记录时间和车型名称
            if (timeItem && modelItem 
                && timeItem->text() == matchingRecord.recordTime.toString("yyyy-MM-dd hh:mm:ss")
                && modelItem->text() == modelName) {
                // 删除这一行
                table->removeRow(row);
                qCInfo(logData) << QString("%1表格第%2行记录已删除 - 位置%3, 车型:%4").arg(lineName).arg(row).arg(position).arg(modelName);
                return;
            }
        }
    }
    
    // 如果没找到匹配的记录，记录警告
    qCWarning(logData) << QString("%1表格中未找到位置%2的记录（车型:%3）").arg(lineName).arg(position).arg(modelName);
}

// 删除数据库中的记录
void MainWindow::deleteTrayRecordInDatabase(const QString &lineName, int position, const QString &modelName)
{
    // 从数据库加载记录，找到匹配的记录
    QList<TrayRecord> records = m_database->loadTrayRecords(lineName);
    
    // 查找匹配的记录（通过位置和车型名称）
    QString positionStr = QString("位置%1").arg(position);
    for (const TrayRecord &record : records) {
        // 匹配位置和车型名称（优先匹配最近的手动操作记录）
        if ((record.position == positionStr || record.position.contains(QString::number(position))) 
            && record.modelType == modelName 
            && (record.operation.contains("手动") || record.operation.contains("送入") || record.operation.contains("投入"))) {
            
            // 删除数据库中的记录
            if (m_database->deleteTrayRecord(record.id, lineName)) {
                qCInfo(logData) << QString("%1数据库记录ID %2已删除").arg(lineName).arg(record.id);
            } else {
                qCWarning(logData) << QString("%1数据库记录ID %2删除失败").arg(lineName).arg(record.id);
            }
            
            return;
        }
    }
    
    // 如果没找到匹配的记录，记录警告
    qCWarning(logData) << QString("%1数据库中未找到位置%2的记录（车型:%3）").arg(lineName).arg(position).arg(modelName);
}

// 检查并移除异常状态的出口数据
void MainWindow::checkAndRemoveAbnormalExit(const QString &lineName)
{
    ED2LineWidget *lineWidget = (lineName == "ED2") ? ui->ed2LineWidget : ui->ed3LineWidget;
    
    // 获取位置数据
    QList<PositionData> positionData = lineWidget->getPositionData();
    
    // 检查出口位置（位置0）是否有数据且状态为异常
    if (positionData.size() > 0 && !positionData[0].isEmpty && positionData[0].status == "异常") {
        qCInfo(logData) << QString("%1出口位置（位置0）检测到异常状态，立即取出").arg(lineName);
        
        // 保存取出时的状态（在取出之前）
        QString exitStatus = positionData[0].status;  // 应该是"异常"
        if (lineName == "ED2") {
            m_ed2ExitStatus = exitStatus;
        } else {
            m_ed3ExitStatus = exitStatus;
        }
        
        // 取出出口数据
        bool removed = lineWidget->removeDataAtExit();
        
        if (removed) {
            qCInfo(logData) << QString("%1异常数据已从出口取出").arg(lineName);
            
            // 取出后，所有位置数据向前移动一个位置
            moveAllPositionsForward(lineName);
            
            // 保存位置数据到数据库
            if (lineName == "ED2") {
                savePositionDataToDatabase();
            } else {
                saveED3PositionDataToDatabase();
            }
        }
    }
}

// 移动所有位置数据向前一个位置（取出后调用）
void MainWindow::moveAllPositionsForward(const QString &lineName)
{
    ED2LineWidget *lineWidget = (lineName == "ED2") ? ui->ed2LineWidget : ui->ed3LineWidget;
    
    // 由于removeDataAtExit已经清空了位置0，现在需要移动所有数据向前
    // 获取当前位置数据（在removeDataAtExit之后，位置0已经是空的）
    QList<PositionData> positionData = lineWidget->getPositionData();
    
    // 从位置0开始，将位置i+1的数据移动到位置i（位置1移到位置0，位置2移到位置1，...）
    // 这实际上就是moveDataForward的逻辑，但我们需要手动实现，因为位置0已经被清空了
    for (int i = 0; i < 29; ++i) {
        if (i + 1 < positionData.size() && !positionData[i + 1].isEmpty) {
            // 更新位置i的数据为位置i+1的数据（保留状态和addEmptyTray标志）
            lineWidget->updatePositionData(i, 
                                          positionData[i + 1].modelType,
                                          positionData[i + 1].quantity,
                                          positionData[i + 1].color,
                                          positionData[i + 1].status.isEmpty() ? "正常" : positionData[i + 1].status,
                                          positionData[i + 1].addEmptyTray);
        } else {
            // 如果位置i+1为空，清空位置i
            lineWidget->clearPositionData(i);
        }
    }
    
    // 清空位置29（入口位置）
    lineWidget->clearPositionData(29);
    
    qCInfo(logData) << QString("%1所有位置数据已向前移动一个位置").arg(lineName);
}

// 库区管理相关方法实现

// 辅助函数：获取空托盘应该更新的车型代码（31311和31312的空托盘都算在31310上）
QString MainWindow::getEmptyTrayModelCode(const QString &modelCode)
{
    // 如果是31311或31312，返回31310；否则返回原车型代码
    if (modelCode == "31311" || modelCode == "31312") {
        return "31310";
    }
    return modelCode;
}

// 辅助函数：获取空托盘应该更新的车型名称（31311和31312的空托盘都算在31310上）
QString MainWindow::getEmptyTrayModelName(const QString &modelCode, const QString &modelName)
{
    // 如果是31311或31312，需要找到31310的车型名称
    if (modelCode == "31311" || modelCode == "31312") {
        QList<ModelManager::ModelInfo> models = m_modelManager->getAllModels();
        for (const auto &model : models) {
            if (model.code == "31310") {
                return model.name;
            }
        }
        // 如果找不到31310，返回原车型名称
        return modelName;
    }
    return modelName;
}

void MainWindow::addWarehouseTableRow(const WarehouseArea &warehouse)
{
    int row = ui->tableWidget_warehouse->rowCount();
    ui->tableWidget_warehouse->insertRow(row);
    
    // 车型代码 - 根据编辑权限设置是否可编辑
    QTableWidgetItem *codeItem = new QTableWidgetItem(warehouse.modelCode);
    if (m_warehouseEditEnabled) {
        codeItem->setFlags(codeItem->flags() | Qt::ItemIsEditable);
    } else {
        codeItem->setFlags(codeItem->flags() & ~Qt::ItemIsEditable);
    }
    ui->tableWidget_warehouse->setItem(row, 0, codeItem);
    
    // 车型名称 - 根据编辑权限设置是否可编辑
    QTableWidgetItem *nameItem = new QTableWidgetItem(warehouse.modelName);
    if (m_warehouseEditEnabled) {
        nameItem->setFlags(nameItem->flags() | Qt::ItemIsEditable);
    } else {
        nameItem->setFlags(nameItem->flags() & ~Qt::ItemIsEditable);
    }
    ui->tableWidget_warehouse->setItem(row, 1, nameItem);
    
    // 最大在库/台（4H）- 根据编辑权限设置是否可编辑
    QTableWidgetItem *maxStockItem = new QTableWidgetItem(QString::number(warehouse.maxStockPerUnit));
    if (m_warehouseEditEnabled) {
        maxStockItem->setFlags(maxStockItem->flags() | Qt::ItemIsEditable);
    } else {
        maxStockItem->setFlags(maxStockItem->flags() & ~Qt::ItemIsEditable);
    }
    ui->tableWidget_warehouse->setItem(row, 2, maxStockItem);
    
    // 标准在库/台（3.5H）- 根据编辑权限设置是否可编辑
    QTableWidgetItem *standardStockItem = new QTableWidgetItem(QString::number(warehouse.standardStockPerUnit));
    if (m_warehouseEditEnabled) {
        standardStockItem->setFlags(standardStockItem->flags() | Qt::ItemIsEditable);
    } else {
        standardStockItem->setFlags(standardStockItem->flags() & ~Qt::ItemIsEditable);
    }
    ui->tableWidget_warehouse->setItem(row, 3, standardStockItem);
    
    // 最小在库/台（2.5H）- 根据编辑权限设置是否可编辑
    QTableWidgetItem *minStockItem = new QTableWidgetItem(QString::number(warehouse.minStockPerUnit));
    if (m_warehouseEditEnabled) {
        minStockItem->setFlags(minStockItem->flags() | Qt::ItemIsEditable);
    } else {
        minStockItem->setFlags(minStockItem->flags() & ~Qt::ItemIsEditable);
    }
    ui->tableWidget_warehouse->setItem(row, 4, minStockItem);
    
    // 警戒在库/台（0.5H）- 根据编辑权限设置是否可编辑
    QTableWidgetItem *alertStockItem = new QTableWidgetItem(QString::number(warehouse.alertStockPerUnit));
    if (m_warehouseEditEnabled) {
        alertStockItem->setFlags(alertStockItem->flags() | Qt::ItemIsEditable);
    } else {
        alertStockItem->setFlags(alertStockItem->flags() & ~Qt::ItemIsEditable);
    }
    ui->tableWidget_warehouse->setItem(row, 5, alertStockItem);
    
    // ED线 - 根据编辑权限设置是否可编辑
    QTableWidgetItem *edLineItem = new QTableWidgetItem(QString::number(warehouse.edLineCount));
    if (m_warehouseEditEnabled) {
        edLineItem->setFlags(edLineItem->flags() | Qt::ItemIsEditable);
    } else {
        edLineItem->setFlags(edLineItem->flags() & ~Qt::ItemIsEditable);
    }
    ui->tableWidget_warehouse->setItem(row, 7, edLineItem);
    
    // 实托盘（个）- 根据编辑权限设置是否可编辑
    QTableWidgetItem *fullTrayItem = new QTableWidgetItem(QString::number(warehouse.fullTrayCount));
    if (m_warehouseEditEnabled) {
        fullTrayItem->setFlags(fullTrayItem->flags() | Qt::ItemIsEditable);
    } else {
        fullTrayItem->setFlags(fullTrayItem->flags() & ~Qt::ItemIsEditable);
    }
    ui->tableWidget_warehouse->setItem(row, 8, fullTrayItem);
    
    // 合计 - 始终不可编辑，计算值 = ED线 + 实托盘
    int totalCount = warehouse.edLineCount + warehouse.fullTrayCount;
    QTableWidgetItem *totalItem = new QTableWidgetItem(QString::number(totalCount));
    totalItem->setFlags(totalItem->flags() & ~Qt::ItemIsEditable);
    ui->tableWidget_warehouse->setItem(row, 9, totalItem);
    
    // 数量 - 始终不可编辑，由合计列乘以系数（车型绑定的quantity）
    int quantityPerTray = 0;
    QList<ModelManager::ModelInfo> models = m_modelManager->getAllModels();
    for (const auto &model : models) {
        if (model.code == warehouse.modelCode || model.name == warehouse.modelName) {
            quantityPerTray = model.quantity;
            break;
        }
    }
    int calculatedQuantity = totalCount * quantityPerTray;
    QTableWidgetItem *quantityItem = new QTableWidgetItem(QString::number(calculatedQuantity));
    quantityItem->setFlags(quantityItem->flags() & ~Qt::ItemIsEditable);
    ui->tableWidget_warehouse->setItem(row, 6, quantityItem);
    
    // 空托盘（个）- 根据编辑权限设置是否可编辑
    // 特殊处理：31311和31312的空托盘显示为0
    int displayEmptyTrayCount = warehouse.emptyTrayCount;
    if (warehouse.modelCode == "31311" || warehouse.modelCode == "31312") {
        displayEmptyTrayCount = 0;  // 强制显示为0
    }
    QTableWidgetItem *emptyTrayItem = new QTableWidgetItem(QString::number(displayEmptyTrayCount));
    if (m_warehouseEditEnabled) {
        emptyTrayItem->setFlags(emptyTrayItem->flags() | Qt::ItemIsEditable);
    } else {
        emptyTrayItem->setFlags(emptyTrayItem->flags() & ~Qt::ItemIsEditable);
    }
    ui->tableWidget_warehouse->setItem(row, 10, emptyTrayItem);
    
    // 备用在库/台 - 根据编辑权限设置是否可编辑
    QTableWidgetItem *backupStockItem = new QTableWidgetItem(QString::number(warehouse.backupStockPerUnit));
    if (m_warehouseEditEnabled) {
        backupStockItem->setFlags(backupStockItem->flags() | Qt::ItemIsEditable);
    } else {
        backupStockItem->setFlags(backupStockItem->flags() & ~Qt::ItemIsEditable);
    }
    ui->tableWidget_warehouse->setItem(row, 11, backupStockItem);
    
    // 更新合计列的颜色
    updateTotalItemColor(row);
    
    // 检查筛选条件，如果新行不符合筛选条件则隐藏
    QMap<int, QString> *filters = getFiltersForTable(ui->tableWidget_warehouse);
    if (filters && !filters->isEmpty()) {
        bool shouldShow = true;
        for (auto it = filters->begin(); it != filters->end(); ++it) {
            int filterColumn = it.key();
            QString filterVal = it.value();
            QTableWidgetItem *item = ui->tableWidget_warehouse->item(row, filterColumn);
            if (item) {
                QString cellValue = item->text();
                // 如果是日期时间列，提取日期部分进行比较
                if (isDateTimeColumn(ui->tableWidget_warehouse, filterColumn)) {
                    cellValue = extractDateFromDateTime(cellValue);
                }
                if (cellValue != filterVal) {
                    shouldShow = false;
                    break;
                }
            } else {
                if (!filterVal.isEmpty()) {
                    shouldShow = false;
                    break;
                }
            }
        }
        ui->tableWidget_warehouse->setRowHidden(row, !shouldShow);
    }
}

void MainWindow::updateWarehouseTableRow(const WarehouseArea &warehouse)
{
    for (int i = 0; i < ui->tableWidget_warehouse->rowCount(); ++i) {
        QTableWidgetItem *item = ui->tableWidget_warehouse->item(i, 0);
        if (item && item->text() == warehouse.modelCode) {
            // 更新车型名称
            ui->tableWidget_warehouse->setItem(i, 1, new QTableWidgetItem(warehouse.modelName));
            // 更新最大在库/台
            QTableWidgetItem *maxStockItem = ui->tableWidget_warehouse->item(i, 2);
            if (maxStockItem) {
                maxStockItem->setText(QString::number(warehouse.maxStockPerUnit));
            } else {
                maxStockItem = new QTableWidgetItem(QString::number(warehouse.maxStockPerUnit));
                if (m_warehouseEditEnabled) {
                    maxStockItem->setFlags(maxStockItem->flags() | Qt::ItemIsEditable);
                }
                ui->tableWidget_warehouse->setItem(i, 2, maxStockItem);
            }
            // 更新标准在库/台
            QTableWidgetItem *standardStockItem = ui->tableWidget_warehouse->item(i, 3);
            if (standardStockItem) {
                standardStockItem->setText(QString::number(warehouse.standardStockPerUnit));
            } else {
                standardStockItem = new QTableWidgetItem(QString::number(warehouse.standardStockPerUnit));
                if (m_warehouseEditEnabled) {
                    standardStockItem->setFlags(standardStockItem->flags() | Qt::ItemIsEditable);
                }
                ui->tableWidget_warehouse->setItem(i, 3, standardStockItem);
            }
            // 更新最小在库/台
            QTableWidgetItem *minStockItem = ui->tableWidget_warehouse->item(i, 4);
            if (minStockItem) {
                minStockItem->setText(QString::number(warehouse.minStockPerUnit));
            } else {
                minStockItem = new QTableWidgetItem(QString::number(warehouse.minStockPerUnit));
                if (m_warehouseEditEnabled) {
                    minStockItem->setFlags(minStockItem->flags() | Qt::ItemIsEditable);
                }
                ui->tableWidget_warehouse->setItem(i, 4, minStockItem);
            }
            if (standardStockItem) {
                standardStockItem->setText(QString::number(warehouse.standardStockPerUnit));
            } else {
                standardStockItem = new QTableWidgetItem(QString::number(warehouse.standardStockPerUnit));
                if (m_warehouseEditEnabled) {
                    standardStockItem->setFlags(standardStockItem->flags() | Qt::ItemIsEditable);
                }
                ui->tableWidget_warehouse->setItem(i, 4, standardStockItem);
            }
            // 更新警戒在库/台
            QTableWidgetItem *alertStockItem = ui->tableWidget_warehouse->item(i, 5);
            if (alertStockItem) {
                alertStockItem->setText(QString::number(warehouse.alertStockPerUnit));
            } else {
                alertStockItem = new QTableWidgetItem(QString::number(warehouse.alertStockPerUnit));
                if (m_warehouseEditEnabled) {
                    alertStockItem->setFlags(alertStockItem->flags() | Qt::ItemIsEditable);
                }
                ui->tableWidget_warehouse->setItem(i, 5, alertStockItem);
            }
            // 更新ED线数量
            QTableWidgetItem *edLineItem = ui->tableWidget_warehouse->item(i, 7);
            if (edLineItem) {
                edLineItem->setText(QString::number(warehouse.edLineCount));
                // 根据编辑权限设置是否可编辑
                if (m_warehouseEditEnabled) {
                    edLineItem->setFlags(edLineItem->flags() | Qt::ItemIsEditable);
                } else {
                    edLineItem->setFlags(edLineItem->flags() & ~Qt::ItemIsEditable);
                }
            } else {
                edLineItem = new QTableWidgetItem(QString::number(warehouse.edLineCount));
                if (m_warehouseEditEnabled) {
                    edLineItem->setFlags(edLineItem->flags() | Qt::ItemIsEditable);
                } else {
                    edLineItem->setFlags(edLineItem->flags() & ~Qt::ItemIsEditable);
                }
                ui->tableWidget_warehouse->setItem(i, 7, edLineItem);
            }
            // 更新实托盘数量
            QTableWidgetItem *fullTrayItem = ui->tableWidget_warehouse->item(i, 8);
            if (fullTrayItem) {
                fullTrayItem->setText(QString::number(warehouse.fullTrayCount));
            }
            // 更新合计列（ED线 + 实托盘）
            int totalCount = warehouse.edLineCount + warehouse.fullTrayCount;
            QTableWidgetItem *totalItem = ui->tableWidget_warehouse->item(i, 9);
            if (totalItem) {
                totalItem->setText(QString::number(totalCount));
            } else {
                totalItem = new QTableWidgetItem(QString::number(totalCount));
                totalItem->setFlags(totalItem->flags() & ~Qt::ItemIsEditable);
                ui->tableWidget_warehouse->setItem(i, 9, totalItem);
            }
            // 更新数量（由合计列乘以系数）
            int quantityPerTray = 0;
            QList<ModelManager::ModelInfo> models = m_modelManager->getAllModels();
            for (const auto &model : models) {
                if (model.code == warehouse.modelCode || model.name == warehouse.modelName) {
                    quantityPerTray = model.quantity;
                    break;
                }
            }
            int calculatedQuantity = totalCount * quantityPerTray;
            QTableWidgetItem *quantityItem = ui->tableWidget_warehouse->item(i, 6);
            if (quantityItem) {
                quantityItem->setText(QString::number(calculatedQuantity));
                quantityItem->setFlags(quantityItem->flags() & ~Qt::ItemIsEditable);
            } else {
                quantityItem = new QTableWidgetItem(QString::number(calculatedQuantity));
                quantityItem->setFlags(quantityItem->flags() & ~Qt::ItemIsEditable);
                ui->tableWidget_warehouse->setItem(i, 6, quantityItem);
            }
            // 更新空托盘数量
            // 特殊处理：31311和31312的空托盘显示为0
            QTableWidgetItem *emptyTrayItem = ui->tableWidget_warehouse->item(i, 10);
            int displayEmptyTrayCount = warehouse.emptyTrayCount;
            if (warehouse.modelCode == "31311" || warehouse.modelCode == "31312") {
                displayEmptyTrayCount = 0;  // 强制显示为0
            }
            if (emptyTrayItem) {
                emptyTrayItem->setText(QString::number(displayEmptyTrayCount));
            }
            // 更新备用在库/台
            QTableWidgetItem *backupStockItem = ui->tableWidget_warehouse->item(i, 11);
            if (backupStockItem) {
                backupStockItem->setText(QString::number(warehouse.backupStockPerUnit));
            } else {
                backupStockItem = new QTableWidgetItem(QString::number(warehouse.backupStockPerUnit));
                if (m_warehouseEditEnabled) {
                    backupStockItem->setFlags(backupStockItem->flags() | Qt::ItemIsEditable);
                }
                ui->tableWidget_warehouse->setItem(i, 11, backupStockItem);
            }
            
            // 更新合计列的颜色
            updateTotalItemColor(i);
            
            break;
        }
    }
}

void MainWindow::removeWarehouseTableRow(const QString &modelCode)
{
    for (int i = 0; i < ui->tableWidget_warehouse->rowCount(); ++i) {
        QTableWidgetItem *item = ui->tableWidget_warehouse->item(i, 0);
        if (item && item->text() == modelCode) {
            ui->tableWidget_warehouse->removeRow(i);
            break;
        }
    }
}

void MainWindow::saveWarehouseAreaToDatabase(const WarehouseArea &warehouse)
{
    if (m_database->saveWarehouseArea(warehouse)) {
        qCInfo(logData) << QString("库区数据已保存 - 车型代码:%1, 车型名称:%2, 数量:%3, 实托盘:%4, 空托盘:%5")
                        .arg(warehouse.modelCode).arg(warehouse.modelName)
                        .arg(warehouse.quantity).arg(warehouse.fullTrayCount).arg(warehouse.emptyTrayCount);
    } else {
        qCWarning(logData) << "库区数据保存失败";
    }
}

void MainWindow::loadWarehouseAreasFromDatabase()
{
    qCInfo(logData) << "从数据库加载库区数据";
    
    QList<WarehouseArea> warehouses = m_database->loadWarehouseAreas();
    
    for (const WarehouseArea &warehouse : warehouses) {
        addWarehouseTableRow(warehouse);
    }
    
    // 为所有行更新合计列的颜色
    for (int i = 0; i < ui->tableWidget_warehouse->rowCount(); ++i) {
        updateTotalItemColor(i);
    }
    
    qCInfo(logData) << QString("加载了%1条库区数据").arg(warehouses.size());
}

void MainWindow::updateTotalItemColor(int row)
{
    // 获取合计列（列9）的item
    QTableWidgetItem *totalItem = ui->tableWidget_warehouse->item(row, 9);
    if (!totalItem) {
        return;
    }
    
    // 获取最大在库/台（列2）、最小在库/台（列4）和警戒在库/台（列5）的值
    QTableWidgetItem *maxStockItem = ui->tableWidget_warehouse->item(row, 2);
    QTableWidgetItem *minStockItem = ui->tableWidget_warehouse->item(row, 4);
    QTableWidgetItem *alertStockItem = ui->tableWidget_warehouse->item(row, 5);
    
    if (!maxStockItem || !minStockItem) {
        // 如果最大或最小在库为空，恢复默认颜色
        totalItem->setBackground(QBrush());
        totalItem->setForeground(QBrush());
        return;
    }
    
    int totalCount = totalItem->text().toInt();
    int maxStockPerUnit = maxStockItem->text().toInt();
    int minStockPerUnit = minStockItem->text().toInt();
    int alertStockPerUnit = alertStockItem ? alertStockItem->text().toInt() : 0;
    
    // 根据合计数量与最大/最小/警戒在库比较来设置颜色
    // 优先级：超过最大在库 > 少于最小在库或少于警戒在库 > 正常范围
    bool needColor = false;
    
    if (maxStockPerUnit > 0 && totalCount > maxStockPerUnit) {
        // 超过最大在库，设置为黄色背景，黑色文字
        totalItem->setBackground(QColor("#ffd93d"));
        totalItem->setForeground(QColor("black"));
        needColor = true;
    } else if ((minStockPerUnit > 0 && totalCount < minStockPerUnit) || 
               (alertStockPerUnit > 0 && totalCount < alertStockPerUnit)) {
        // 少于最小在库或少于警戒在库，设置为红色背景，白色文字
        totalItem->setBackground(QColor("#ff6b6b"));
        totalItem->setForeground(QColor("white"));
        needColor = true;
    }
    
    // 如果不需要设置颜色，恢复默认颜色
    if (!needColor) {
        totalItem->setBackground(QBrush());
        totalItem->setForeground(QBrush());
    }
}

void MainWindow::updateWarehouseOnExit(const QString &modelName, int trayCount)
{
    qCInfo(logData) << QString("更新库区数据 - 车型:%1, 托盘数:%2").arg(modelName).arg(trayCount);
    
    // 从车型管理获取车型代码和每个托盘的数量
    QString modelCode = "";
    int quantityPerTray = 0;
    
    QList<ModelManager::ModelInfo> models = m_modelManager->getAllModels();
    for (const auto &model : models) {
        if (model.name == modelName) {
            modelCode = model.code;
            quantityPerTray = model.quantity;
            break;
        }
    }
    
    if (modelCode.isEmpty()) {
        qCWarning(logData) << QString("未找到车型:%1的代码，无法更新库区数据").arg(modelName);
        return;
    }
    
    // 从数据库加载库区数据
    QList<WarehouseArea> warehouses = m_database->loadWarehouseAreas();
    WarehouseArea warehouse;
    bool found = false;
    
    for (const WarehouseArea &wh : warehouses) {
        if (wh.modelCode == modelCode) {
            warehouse = wh;
            found = true;
            break;
        }
    }
    
    if (!found) {
        // 如果库区中没有该车型，创建一个新的记录
        warehouse.modelCode = modelCode;
        warehouse.modelName = modelName;
        warehouse.quantity = 0;
        warehouse.fullTrayCount = 0;
        warehouse.emptyTrayCount = 0;
    }
    
    // 更新库区数据：
    // 1. 数量增加 = 取出的托盘数 * 车型管理绑定的数量
    warehouse.quantity += trayCount * quantityPerTray;
    
    // 2. 实托盘 +1（每个托盘）
    warehouse.fullTrayCount += trayCount;
    
    // 3. ED线 -1（每个托盘）
    if (warehouse.edLineCount >= trayCount) {
        warehouse.edLineCount -= trayCount;
    } else {
        qCWarning(logData) << QString("ED线数量不足，当前:%1, 需要减少:%2").arg(warehouse.edLineCount).arg(trayCount);
        warehouse.edLineCount = 0;
    }
    
    // 4. 空托盘数量不变（不需要修改）
    
    // 保存到数据库
    if (m_database->saveWarehouseArea(warehouse)) {
        qCInfo(logData) << QString("库区数据已更新 - 车型代码:%1, 车型名称:%2, 数量:%3(+%4), 实托盘:%5(+%6), ED线:%7(-%8)")
                        .arg(warehouse.modelCode).arg(warehouse.modelName)
                        .arg(warehouse.quantity).arg(trayCount * quantityPerTray)
                        .arg(warehouse.fullTrayCount).arg(trayCount)
                        .arg(warehouse.edLineCount).arg(trayCount);
        
        // 更新表格显示
        updateWarehouseTableRow(warehouse);
    } else {
        qCWarning(logData) << "库区数据更新失败";
    }
}

void MainWindow::updateWarehouseOnEntry(const QString &modelName)
{
    qCInfo(logData) << QString("ED进入 - 更新库区数据 - 车型:%1").arg(modelName);
    
    // 从车型管理获取车型代码
    QString modelCode = "";
    
    QList<ModelManager::ModelInfo> models = m_modelManager->getAllModels();
    for (const auto &model : models) {
        if (model.name == modelName) {
            modelCode = model.code;
            break;
        }
    }
    
    if (modelCode.isEmpty()) {
        qCWarning(logData) << QString("未找到车型:%1的代码，无法更新库区数据").arg(modelName);
        return;
    }
    
    // 从数据库加载库区数据
    QList<WarehouseArea> warehouses = m_database->loadWarehouseAreas();
    WarehouseArea warehouse;
    bool found = false;
    
    for (const WarehouseArea &wh : warehouses) {
        if (wh.modelCode == modelCode) {
            warehouse = wh;
            found = true;
            break;
        }
    }
    
    if (!found) {
        // 如果库区中没有该车型，创建一个新的记录
        warehouse.modelCode = modelCode;
        warehouse.modelName = modelName;
        warehouse.quantity = 0;
        warehouse.fullTrayCount = 0;
        warehouse.emptyTrayCount = 0;
        warehouse.edLineCount = 0;
    }
    
    // 更新库区数据：ED线 +1
    warehouse.edLineCount += 1;
    
    // 保存到数据库
    if (m_database->saveWarehouseArea(warehouse)) {
        qCInfo(logData) << QString("库区数据已更新 - 车型代码:%1, 车型名称:%2, ED线:%3(+1)")
                        .arg(warehouse.modelCode).arg(warehouse.modelName)
                        .arg(warehouse.edLineCount);
        
        // 更新表格显示
        updateWarehouseTableRow(warehouse);
    } else {
        qCWarning(logData) << "库区数据更新失败";
    }
}

void MainWindow::updateWarehouseEdLine(const QString &modelName, int delta)
{
    qCInfo(logData) << QString("更新库区ED线 - 车型:%1, 变化量:%2").arg(modelName).arg(delta);
    
    // 从车型管理获取车型代码
    QString modelCode = "";
    
    QList<ModelManager::ModelInfo> models = m_modelManager->getAllModels();
    for (const auto &model : models) {
        if (model.name == modelName) {
            modelCode = model.code;
            break;
        }
    }
    
    if (modelCode.isEmpty()) {
        qCWarning(logData) << QString("未找到车型:%1的代码，无法更新库区ED线").arg(modelName);
        return;
    }
    
    // 从数据库加载库区数据
    QList<WarehouseArea> warehouses = m_database->loadWarehouseAreas();
    WarehouseArea warehouse;
    bool found = false;
    
    for (const WarehouseArea &wh : warehouses) {
        if (wh.modelCode == modelCode) {
            warehouse = wh;
            found = true;
            break;
        }
    }
    
    if (!found) {
        // 如果库区中没有该车型，创建一个新的记录
        warehouse.modelCode = modelCode;
        warehouse.modelName = modelName;
        warehouse.quantity = 0;
        warehouse.fullTrayCount = 0;
        warehouse.emptyTrayCount = 0;
        warehouse.edLineCount = 0;
    }
    
    // 更新ED线数量
    warehouse.edLineCount += delta;
    if (warehouse.edLineCount < 0) {
        qCWarning(logData) << QString("ED线数量不能为负数，已设置为0 - 车型:%1").arg(modelName);
        warehouse.edLineCount = 0;
    }
    
    // 保存到数据库
    if (m_database->saveWarehouseArea(warehouse)) {
        qCInfo(logData) << QString("库区ED线已更新 - 车型代码:%1, 车型名称:%2, ED线:%3(%4%5)")
                        .arg(warehouse.modelCode).arg(warehouse.modelName)
                        .arg(warehouse.edLineCount)
                        .arg(delta >= 0 ? "+" : "")
                        .arg(delta);
        
        // 更新表格显示
        updateWarehouseTableRow(warehouse);
    } else {
        qCWarning(logData) << "库区ED线更新失败";
    }
}

void MainWindow::updateWarehouseOnAgtEmptyTrayIn(const QString &modelName)
{
    qCInfo(logData) << QString("AGT空托盘搬入 - 更新库区数据 - 车型:%1").arg(modelName);
    
    // 从车型管理获取车型代码
    QString modelCode = "";
    
    QList<ModelManager::ModelInfo> models = m_modelManager->getAllModels();
    for (const auto &model : models) {
        if (model.name == modelName) {
            modelCode = model.code;
            break;
        }
    }
    
    if (modelCode.isEmpty()) {
        qCWarning(logData) << QString("未找到车型:%1的代码，无法更新库区数据").arg(modelName);
        return;
    }
    
    // 特殊处理：31311和31312的空托盘都算在31310上
    QString emptyTrayModelCode = getEmptyTrayModelCode(modelCode);
    QString emptyTrayModelName = getEmptyTrayModelName(modelCode, modelName);
    
    // 从数据库加载库区数据
    QList<WarehouseArea> warehouses = m_database->loadWarehouseAreas();
    WarehouseArea warehouse;
    bool found = false;
    
    for (const WarehouseArea &wh : warehouses) {
        if (wh.modelCode == emptyTrayModelCode) {
            warehouse = wh;
            found = true;
            break;
        }
    }
    
    if (!found) {
        // 如果库区中没有该车型，创建一个新的记录
        warehouse.modelCode = emptyTrayModelCode;
        warehouse.modelName = emptyTrayModelName;
        warehouse.quantity = 0;
        warehouse.fullTrayCount = 0;
        warehouse.emptyTrayCount = 0;
    }
    
    // 更新库区数据：
    // 1. 数量不变
    // 2. 实托盘数量不变
    // 3. 空托盘数量 -1（空托盘搬入，从库区取出）
    if (warehouse.emptyTrayCount > 0) {
        warehouse.emptyTrayCount -= 1;
    } else {
        qCWarning(logData) << QString("车型:%1的空托盘数量为0，无法减少").arg(emptyTrayModelName);
        return;
    }
    
    // 保存到数据库
    if (m_database->saveWarehouseArea(warehouse)) {
        qCInfo(logData) << QString("库区数据已更新 - 车型代码:%1, 车型名称:%2, 空托盘:%3(-1)")
                        .arg(warehouse.modelCode).arg(warehouse.modelName)
                        .arg(warehouse.emptyTrayCount);
        
        // 更新表格显示
        updateWarehouseTableRow(warehouse);
        
        // 如果原车型是31311或31312，也需要更新它们的显示（显示空托盘为0）
        if (modelCode == "31311" || modelCode == "31312") {
            QList<WarehouseArea> allWarehouses = m_database->loadWarehouseAreas();
            for (const WarehouseArea &wh : allWarehouses) {
                if (wh.modelCode == modelCode) {
                    WarehouseArea displayWarehouse = wh;
                    displayWarehouse.emptyTrayCount = 0;  // 强制显示为0
                    updateWarehouseTableRow(displayWarehouse);
                    break;
                }
            }
        }
    } else {
        qCWarning(logData) << "库区数据更新失败";
    }
}

void MainWindow::updateWarehouseOnAssembly(const QString &modelName)
{
    qCInfo(logData) << QString("总装 - 更新库区数据 - 车型:%1").arg(modelName);
    
    // 从车型管理获取车型代码和每个托盘的数量
    QString modelCode = "";
    int quantityPerTray = 0;
    
    QList<ModelManager::ModelInfo> models = m_modelManager->getAllModels();
    for (const auto &model : models) {
        if (model.name == modelName) {
            modelCode = model.code;
            quantityPerTray = model.quantity;
            break;
        }
    }
    
    if (modelCode.isEmpty()) {
        qCWarning(logData) << QString("未找到车型:%1的代码，无法更新库区数据").arg(modelName);
        return;
    }
    
    // 从数据库加载库区数据
    QList<WarehouseArea> warehouses = m_database->loadWarehouseAreas();
    WarehouseArea warehouse;
    bool found = false;
    
    for (const WarehouseArea &wh : warehouses) {
        if (wh.modelCode == modelCode) {
            warehouse = wh;
            found = true;
            break;
        }
    }
    
    if (!found) {
        // 如果库区中没有该车型，创建一个新的记录
        warehouse.modelCode = modelCode;
        warehouse.modelName = modelName;
        warehouse.quantity = 0;
        warehouse.fullTrayCount = 0;
        warehouse.emptyTrayCount = 0;
    }
    
    // 更新库区数据：
    // 1. 数量减少 = 车型管理绑定的数量（总装消耗了数量）
    if (warehouse.quantity >= quantityPerTray) {
        warehouse.quantity -= quantityPerTray;
    } else {
        qCWarning(logData) << QString("车型:%1的数量不足，当前:%2, 需要减少:%3").arg(modelName).arg(warehouse.quantity).arg(quantityPerTray);
        warehouse.quantity = 0;  // 设置为0，避免负数
    }
    
    // 2. 实托盘 -1（总装消耗了一个实托盘）
    if (warehouse.fullTrayCount > 0) {
        warehouse.fullTrayCount -= 1;
    } else {
        qCWarning(logData) << QString("车型:%1的实托盘数量为0，无法减少").arg(modelName);
    }
    
    // 3. 空托盘 +1（总装后产生一个空托盘）
    // 特殊处理：31311和31312的空托盘都算在31310上
    QString emptyTrayModelCode = getEmptyTrayModelCode(modelCode);
    QString emptyTrayModelName = getEmptyTrayModelName(modelCode, modelName);
    
    // 如果原车型是31311或31312，需要更新31310的空托盘
    if (emptyTrayModelCode != modelCode) {
        // 从数据库加载31310的库区数据
        QList<WarehouseArea> allWarehouses = m_database->loadWarehouseAreas();
        WarehouseArea emptyTrayWarehouse;
        bool foundEmptyTray = false;
        
        for (const WarehouseArea &wh : allWarehouses) {
            if (wh.modelCode == emptyTrayModelCode) {
                emptyTrayWarehouse = wh;
                foundEmptyTray = true;
                break;
            }
        }
        
        if (!foundEmptyTray) {
            emptyTrayWarehouse.modelCode = emptyTrayModelCode;
            emptyTrayWarehouse.modelName = emptyTrayModelName;
            emptyTrayWarehouse.quantity = 0;
            emptyTrayWarehouse.fullTrayCount = 0;
            emptyTrayWarehouse.emptyTrayCount = 0;
        }
        
        emptyTrayWarehouse.emptyTrayCount += 1;
        
        // 保存31310的空托盘更新
        if (m_database->saveWarehouseArea(emptyTrayWarehouse)) {
            qCInfo(logData) << QString("库区数据已更新（空托盘合并到31310） - 车型代码:%1, 车型名称:%2, 空托盘:%3(+1)")
                            .arg(emptyTrayWarehouse.modelCode).arg(emptyTrayWarehouse.modelName)
                            .arg(emptyTrayWarehouse.emptyTrayCount);
            updateWarehouseTableRow(emptyTrayWarehouse);
        }
    } else {
        warehouse.emptyTrayCount += 1;
    }
    
    // 保存到数据库
    if (m_database->saveWarehouseArea(warehouse)) {
        qCInfo(logData) << QString("库区数据已更新 - 车型代码:%1, 车型名称:%2, 数量:%3(-%4), 实托盘:%5(-1), 空托盘:%6(+1)")
                        .arg(warehouse.modelCode).arg(warehouse.modelName)
                        .arg(warehouse.quantity).arg(quantityPerTray)
                        .arg(warehouse.fullTrayCount).arg(warehouse.emptyTrayCount);
        
        // 更新表格显示
        updateWarehouseTableRow(warehouse);
        
        // 如果原车型是31311或31312，也需要更新它们的显示（显示空托盘为0）
        if (modelCode == "31311" || modelCode == "31312") {
            WarehouseArea displayWarehouse = warehouse;
            displayWarehouse.emptyTrayCount = 0;  // 强制显示为0
            updateWarehouseTableRow(displayWarehouse);
        }
    } else {
        qCWarning(logData) << "库区数据更新失败";
    }
}

void MainWindow::updateWarehouseOnBackup(const QString &modelName)
{
    qCInfo(logData) << QString("BACKUP - 更新库区数据 - 车型:%1").arg(modelName);
    
    // 从车型管理获取车型代码和每个托盘的数量
    QString modelCode = "";
    int quantityPerTray = 0;
    
    QList<ModelManager::ModelInfo> models = m_modelManager->getAllModels();
    for (const auto &model : models) {
        if (model.name == modelName) {
            modelCode = model.code;
            quantityPerTray = model.quantity;
            break;
        }
    }
    
    if (modelCode.isEmpty()) {
        qCWarning(logData) << QString("未找到车型:%1的代码，无法更新库区数据").arg(modelName);
        return;
    }
    
    // 从数据库加载库区数据
    QList<WarehouseArea> warehouses = m_database->loadWarehouseAreas();
    WarehouseArea warehouse;
    bool found = false;
    
    for (const WarehouseArea &wh : warehouses) {
        if (wh.modelCode == modelCode) {
            warehouse = wh;
            found = true;
            break;
        }
    }
    
    if (!found) {
        // 如果库区中没有该车型，创建一个新的记录
        warehouse.modelCode = modelCode;
        warehouse.modelName = modelName;
        warehouse.quantity = 0;
        warehouse.fullTrayCount = 0;
        warehouse.emptyTrayCount = 0;
    }
    
    // 更新库区数据（BACKUP操作）：
    // 1. 数量减少 = 车型管理绑定的数量
    if (warehouse.quantity >= quantityPerTray) {
        warehouse.quantity -= quantityPerTray;
    } else {
        qCWarning(logData) << QString("车型:%1的数量不足，当前:%2, 需要减少:%3").arg(modelName).arg(warehouse.quantity).arg(quantityPerTray);
        warehouse.quantity = 0;  // 设置为0，避免负数
    }
    
    // 2. 实托盘 -1
    if (warehouse.fullTrayCount > 0) {
        warehouse.fullTrayCount -= 1;
    } else {
        qCWarning(logData) << QString("车型:%1的实托盘数量为0，无法减少").arg(modelName);
    }
    
    // 3. 空托盘 +1
    // 特殊处理：31311和31312的空托盘都算在31310上
    QString emptyTrayModelCode = getEmptyTrayModelCode(modelCode);
    QString emptyTrayModelName = getEmptyTrayModelName(modelCode, modelName);
    
    // 如果原车型是31311或31312，需要更新31310的空托盘
    if (emptyTrayModelCode != modelCode) {
        // 从数据库加载31310的库区数据
        QList<WarehouseArea> allWarehouses = m_database->loadWarehouseAreas();
        WarehouseArea emptyTrayWarehouse;
        bool foundEmptyTray = false;
        
        for (const WarehouseArea &wh : allWarehouses) {
            if (wh.modelCode == emptyTrayModelCode) {
                emptyTrayWarehouse = wh;
                foundEmptyTray = true;
                break;
            }
        }
        
        if (!foundEmptyTray) {
            emptyTrayWarehouse.modelCode = emptyTrayModelCode;
            emptyTrayWarehouse.modelName = emptyTrayModelName;
            emptyTrayWarehouse.quantity = 0;
            emptyTrayWarehouse.fullTrayCount = 0;
            emptyTrayWarehouse.emptyTrayCount = 0;
        }
        
        emptyTrayWarehouse.emptyTrayCount += 1;
        
        // 保存31310的空托盘更新
        if (m_database->saveWarehouseArea(emptyTrayWarehouse)) {
            qCInfo(logData) << QString("BACKUP库区数据已更新（空托盘合并到31310） - 车型代码:%1, 车型名称:%2, 空托盘:%3(+1)")
                            .arg(emptyTrayWarehouse.modelCode).arg(emptyTrayWarehouse.modelName)
                            .arg(emptyTrayWarehouse.emptyTrayCount);
            updateWarehouseTableRow(emptyTrayWarehouse);
        }
    } else {
        warehouse.emptyTrayCount += 1;
    }
    
    // 保存到数据库
    if (m_database->saveWarehouseArea(warehouse)) {
        qCInfo(logData) << QString("BACKUP库区数据已更新 - 车型代码:%1, 车型名称:%2, 数量:%3(-%4), 实托盘:%5(-1), 空托盘:%6(+1)")
                        .arg(warehouse.modelCode).arg(warehouse.modelName)
                        .arg(warehouse.quantity).arg(quantityPerTray)
                        .arg(warehouse.fullTrayCount).arg(warehouse.emptyTrayCount);
        
        // 更新表格显示
        updateWarehouseTableRow(warehouse);
        
        // 如果原车型是31311或31312，也需要更新它们的显示（显示空托盘为0）
        if (modelCode == "31311" || modelCode == "31312") {
            WarehouseArea displayWarehouse = warehouse;
            displayWarehouse.emptyTrayCount = 0;  // 强制显示为0
            updateWarehouseTableRow(displayWarehouse);
        }
    } else {
        qCWarning(logData) << "BACKUP库区数据更新失败";
    }
}

void MainWindow::updateWarehouseEmptyTrayOnAbnormalExit(const QString &modelName)
{
    qCInfo(logData) << QString("异常取出（带空托盘+1标志） - 更新库区空托盘 - 车型:%1").arg(modelName);
    
    // 从车型管理获取车型代码
    QString modelCode = "";
    
    QList<ModelManager::ModelInfo> models = m_modelManager->getAllModels();
    for (const auto &model : models) {
        if (model.name == modelName) {
            modelCode = model.code;
            break;
        }
    }
    
    if (modelCode.isEmpty()) {
        qCWarning(logData) << QString("未找到车型:%1的代码，无法更新库区数据").arg(modelName);
        return;
    }
    
    // 从数据库加载库区数据
    QList<WarehouseArea> warehouses = m_database->loadWarehouseAreas();
    WarehouseArea warehouse;
    bool found = false;
    
    for (const WarehouseArea &wh : warehouses) {
        if (wh.modelCode == modelCode) {
            warehouse = wh;
            found = true;
            break;
        }
    }
    
    if (!found) {
        // 如果库区中没有该车型，创建一个新的记录
        warehouse.modelCode = modelCode;
        warehouse.modelName = modelName;
        warehouse.quantity = 0;
        warehouse.fullTrayCount = 0;
        warehouse.emptyTrayCount = 0;
    }
    
    // 更新库区数据：
    // 1. 数量不变
    // 2. 实托盘数量不变
    // 3. 空托盘数量 +1（异常取出时，如果设置了addEmptyTray标志，空托盘+1）
    // 特殊处理：31311和31312的空托盘都算在31310上
    QString emptyTrayModelCode = getEmptyTrayModelCode(modelCode);
    QString emptyTrayModelName = getEmptyTrayModelName(modelCode, modelName);
    
    // 如果原车型是31311或31312，需要更新31310的空托盘
    if (emptyTrayModelCode != modelCode) {
        // 从数据库加载31310的库区数据
        QList<WarehouseArea> allWarehouses = m_database->loadWarehouseAreas();
        WarehouseArea emptyTrayWarehouse;
        bool foundEmptyTray = false;
        
        for (const WarehouseArea &wh : allWarehouses) {
            if (wh.modelCode == emptyTrayModelCode) {
                emptyTrayWarehouse = wh;
                foundEmptyTray = true;
                break;
            }
        }
        
        if (!foundEmptyTray) {
            emptyTrayWarehouse.modelCode = emptyTrayModelCode;
            emptyTrayWarehouse.modelName = emptyTrayModelName;
            emptyTrayWarehouse.quantity = 0;
            emptyTrayWarehouse.fullTrayCount = 0;
            emptyTrayWarehouse.emptyTrayCount = 0;
        }
        
        emptyTrayWarehouse.emptyTrayCount += 1;
        
        // 保存31310的空托盘更新
        if (m_database->saveWarehouseArea(emptyTrayWarehouse)) {
            qCInfo(logData) << QString("库区数据已更新（空托盘合并到31310） - 车型代码:%1, 车型名称:%2, 空托盘:%3(+1)")
                            .arg(emptyTrayWarehouse.modelCode).arg(emptyTrayWarehouse.modelName)
                            .arg(emptyTrayWarehouse.emptyTrayCount);
            updateWarehouseTableRow(emptyTrayWarehouse);
        }
        
        // 更新原车型的显示（显示空托盘为0）
        WarehouseArea displayWarehouse = warehouse;
        displayWarehouse.emptyTrayCount = 0;  // 强制显示为0
        updateWarehouseTableRow(displayWarehouse);
    } else {
        warehouse.emptyTrayCount += 1;
        
        // 保存到数据库
        if (m_database->saveWarehouseArea(warehouse)) {
            qCInfo(logData) << QString("库区数据已更新 - 车型代码:%1, 车型名称:%2, 空托盘:%3(+1)")
                            .arg(warehouse.modelCode).arg(warehouse.modelName)
                            .arg(warehouse.emptyTrayCount);
            
            // 更新表格显示
            updateWarehouseTableRow(warehouse);
        } else {
            qCWarning(logData) << "库区数据更新失败";
        }
    }
}

void MainWindow::onEditWarehouseClicked()
{
    qCInfo(logData) << "用户点击修改数量按钮";
    
    // 弹出密码输入对话框
    bool ok;
    QString password = QInputDialog::getText(this, "密码验证", "请输入密码:", 
                                             QLineEdit::Password, "", &ok);
    
    if (!ok) {
        qCInfo(logData) << "用户取消密码输入";
        return;
    }
    
    // 验证密码（接受默认密码或用户设置的密码）
    if (validateWarehousePassword(password)) {
        qCInfo(logData) << "密码验证成功，启用库区表格编辑";
        setWarehouseTableEditable(true);
        QMessageBox::information(this, "成功", "密码验证成功，现在可以修改库区数据了！");
    } else {
        qCWarning(logData) << "密码验证失败";
        QMessageBox::warning(this, "错误", "密码错误，无法修改库区数据！");
    }
}

void MainWindow::setWarehouseTableEditable(bool editable)
{
    m_warehouseEditEnabled = editable;
    
    // 设置表格的可编辑列的编辑权限
    // 可编辑列：0=车型代码, 1=车型名称, 2=最大在库/台, 3=标准在库/台, 4=最小在库/台, 5=警戒在库/台, 7=ED线, 8=实托盘, 10=空托盘, 11=备用在库/台
    // 注意：数量列（列6）、合计（列9）始终不可编辑
    for (int row = 0; row < ui->tableWidget_warehouse->rowCount(); ++row) {
        // 车型代码（列0）
        QTableWidgetItem *codeItem = ui->tableWidget_warehouse->item(row, 0);
        if (codeItem) {
            if (editable) {
                codeItem->setFlags(codeItem->flags() | Qt::ItemIsEditable);
            } else {
                codeItem->setFlags(codeItem->flags() & ~Qt::ItemIsEditable);
            }
        }
        
        // 车型名称（列1）
        QTableWidgetItem *nameItem = ui->tableWidget_warehouse->item(row, 1);
        if (nameItem) {
            if (editable) {
                nameItem->setFlags(nameItem->flags() | Qt::ItemIsEditable);
            } else {
                nameItem->setFlags(nameItem->flags() & ~Qt::ItemIsEditable);
            }
        }
        
        // 最大在库/台（列2）
        QTableWidgetItem *maxStockItem = ui->tableWidget_warehouse->item(row, 2);
        if (maxStockItem) {
            if (editable) {
                maxStockItem->setFlags(maxStockItem->flags() | Qt::ItemIsEditable);
            } else {
                maxStockItem->setFlags(maxStockItem->flags() & ~Qt::ItemIsEditable);
            }
        }
        
        // 标准在库/台（列3）
        QTableWidgetItem *standardStockItem = ui->tableWidget_warehouse->item(row, 3);
        if (standardStockItem) {
            if (editable) {
                standardStockItem->setFlags(standardStockItem->flags() | Qt::ItemIsEditable);
            } else {
                standardStockItem->setFlags(standardStockItem->flags() & ~Qt::ItemIsEditable);
            }
        }
        
        // 最小在库/台（列4）
        QTableWidgetItem *minStockItem = ui->tableWidget_warehouse->item(row, 4);
        if (minStockItem) {
            if (editable) {
                minStockItem->setFlags(minStockItem->flags() | Qt::ItemIsEditable);
            } else {
                minStockItem->setFlags(minStockItem->flags() & ~Qt::ItemIsEditable);
            }
        }
        
        // 警戒在库/台（列5）
        QTableWidgetItem *alertStockItem = ui->tableWidget_warehouse->item(row, 5);
        if (alertStockItem) {
            if (editable) {
                alertStockItem->setFlags(alertStockItem->flags() | Qt::ItemIsEditable);
            } else {
                alertStockItem->setFlags(alertStockItem->flags() & ~Qt::ItemIsEditable);
            }
        }
        
        // 数量列（列6）- 始终不可编辑
        QTableWidgetItem *quantityItem = ui->tableWidget_warehouse->item(row, 6);
        if (quantityItem) {
            quantityItem->setFlags(quantityItem->flags() & ~Qt::ItemIsEditable);
        }
        
        // ED线（列7）
        QTableWidgetItem *edLineItem = ui->tableWidget_warehouse->item(row, 7);
        if (edLineItem) {
            if (editable) {
                edLineItem->setFlags(edLineItem->flags() | Qt::ItemIsEditable);
            } else {
                edLineItem->setFlags(edLineItem->flags() & ~Qt::ItemIsEditable);
            }
        }
        
        // 实托盘列（列8）
        QTableWidgetItem *fullTrayItem = ui->tableWidget_warehouse->item(row, 8);
        if (fullTrayItem) {
            if (editable) {
                fullTrayItem->setFlags(fullTrayItem->flags() | Qt::ItemIsEditable);
            } else {
                fullTrayItem->setFlags(fullTrayItem->flags() & ~Qt::ItemIsEditable);
            }
        }
        
        // 合计列（列9）- 始终不可编辑
        QTableWidgetItem *totalItem = ui->tableWidget_warehouse->item(row, 9);
        if (totalItem) {
            totalItem->setFlags(totalItem->flags() & ~Qt::ItemIsEditable);
        }
        
        // 空托盘列（列10）
        QTableWidgetItem *emptyTrayItem = ui->tableWidget_warehouse->item(row, 10);
        if (emptyTrayItem) {
            if (editable) {
                emptyTrayItem->setFlags(emptyTrayItem->flags() | Qt::ItemIsEditable);
            } else {
                emptyTrayItem->setFlags(emptyTrayItem->flags() & ~Qt::ItemIsEditable);
            }
        }
        
        // 备用在库/台（列11）
        QTableWidgetItem *backupStockItem = ui->tableWidget_warehouse->item(row, 11);
        if (backupStockItem) {
            if (editable) {
                backupStockItem->setFlags(backupStockItem->flags() | Qt::ItemIsEditable);
            } else {
                backupStockItem->setFlags(backupStockItem->flags() & ~Qt::ItemIsEditable);
            }
        }
    }
    
    qCInfo(logData) << QString("库区表格编辑权限已%1").arg(editable ? "启用" : "禁用");
}

void MainWindow::onTabChanged(int index)
{
    // 如果正在验证密码，直接返回，避免递归调用
    if (m_isVerifyingPassword) {
        return;
    }
    
    // 检查是否切换到系统设置标签页
    int systemSettingsIndex = ui->tabWidget->indexOf(ui->tab_system_settings);
    if (index == systemSettingsIndex) {
        // 立即切换回上一个标签页（阻止进入系统设置界面）
        ui->tabWidget->blockSignals(true);  // 阻止信号，避免递归
        ui->tabWidget->setCurrentIndex(m_previousTabIndex);
        ui->tabWidget->blockSignals(false);
        
        // 设置验证标志
        m_isVerifyingPassword = true;
        
        // 弹出密码输入框
        bool ok;
        QString password = QInputDialog::getText(
            this,
            "密码验证",
            "请输入密码以进入系统设置：",
            QLineEdit::Password,
            "",
            &ok
        );
        
        if (!ok) {
            // 用户取消输入
            qCInfo(logData) << "用户取消密码输入，阻止进入系统设置";
            m_isVerifyingPassword = false;
            return;
        }
        
        // 验证密码
        if (!validateWarehousePassword(password)) {
            // 密码验证失败
            qCWarning(logData) << "进入系统设置密码验证失败";
            QMessageBox::warning(this, "错误", "密码错误，无法进入系统设置！");
            m_isVerifyingPassword = false;
            return;
        }
        
        // 密码验证成功，切换到系统设置标签页
        qCInfo(logData) << "进入系统设置密码验证成功";
        ui->tabWidget->blockSignals(true);  // 阻止信号，避免再次触发验证
        ui->tabWidget->setCurrentIndex(systemSettingsIndex);
        ui->tabWidget->blockSignals(false);
        m_isVerifyingPassword = false;
    } else {
        // 不是切换到系统设置标签页，保存当前索引作为上一个标签页
        m_previousTabIndex = index;
    }
    
    // 当切换标签页时，禁用库区表格编辑权限
    if (m_warehouseEditEnabled) {
        qCInfo(logData) << "标签页切换，禁用库区表格编辑权限";
        setWarehouseTableEditable(false);
    }
    
    // 当切换标签页时，禁用车型表格编辑权限
    if (m_modelEditEnabled) {
        qCInfo(logData) << "标签页切换，禁用车型表格编辑权限";
        m_modelEditEnabled = false;
        ui->tableWidget_models->setEditTriggers(QAbstractItemView::NoEditTriggers);
    }
}

void MainWindow::onChangePasswordClicked()
{
    qCInfo(logData) << "用户点击修改密码按钮";
    
    // 获取输入的密码
    QString oldPassword = ui->lineEdit_old_password->text();
    QString newPassword = ui->lineEdit_new_password->text();
    QString confirmPassword = ui->lineEdit_confirm_password->text();
    
    // 验证当前密码（接受默认密码或用户设置的密码）
    if (!validateWarehousePassword(oldPassword)) {
        QMessageBox::warning(this, "错误", "当前密码错误！");
        ui->lineEdit_old_password->clear();
        ui->lineEdit_old_password->setFocus();
        return;
    }
    
    // 验证新密码
    if (newPassword.isEmpty()) {
        QMessageBox::warning(this, "错误", "新密码不能为空！");
        ui->lineEdit_new_password->setFocus();
        return;
    }
    
    // 验证确认密码
    if (newPassword != confirmPassword) {
        QMessageBox::warning(this, "错误", "新密码和确认密码不一致！");
        ui->lineEdit_confirm_password->clear();
        ui->lineEdit_confirm_password->setFocus();
        return;
    }
    
    // 保存新密码到数据库
    if (m_database->saveSystemConfig("warehouse_password", newPassword)) {
        m_warehousePassword = newPassword;  // 更新内存中的密码
        qCInfo(logData) << "密码修改成功";
        
        // 清空输入框
        ui->lineEdit_old_password->clear();
        ui->lineEdit_new_password->clear();
        ui->lineEdit_confirm_password->clear();
        
        QMessageBox::information(this, "成功", "密码修改成功！");
    } else {
        qCWarning(logData) << "密码保存失败";
        QMessageBox::critical(this, "错误", "密码保存失败，请查看日志！");
    }
}

void MainWindow::onResetPasswordClicked()
{
    qCInfo(logData) << "用户点击重置密码按钮";
    
    // 弹出对话框，要求输入默认密码666888
    bool ok;
    QString defaultPassword = QInputDialog::getText(
        this,
        "重置密码",
        QString("请输入默认密码（%1）以重置密码：").arg(DEFAULT_WAREHOUSE_PASSWORD),
        QLineEdit::Password,
        "",
        &ok
    );
    
    if (!ok) {
        qCInfo(logData) << "用户取消了重置密码操作";
        return;
    }
    
    // 验证默认密码
    if (defaultPassword != DEFAULT_WAREHOUSE_PASSWORD) {
        QMessageBox::warning(this, "错误", "默认密码错误，无法重置密码！");
        qCWarning(logData) << "重置密码失败：默认密码错误";
        return;
    }
    
    // 验证通过，弹出对话框设置新密码
    QString newPassword = QInputDialog::getText(
        this,
        "设置新密码",
        "请输入新密码：",
        QLineEdit::Password,
        "",
        &ok
    );
    
    if (!ok) {
        qCInfo(logData) << "用户取消了设置新密码操作";
        return;
    }
    
    // 验证新密码
    if (newPassword.isEmpty()) {
        QMessageBox::warning(this, "错误", "新密码不能为空！");
        return;
    }
    
    // 确认新密码
    QString confirmPassword = QInputDialog::getText(
        this,
        "确认新密码",
        "请再次输入新密码以确认：",
        QLineEdit::Password,
        "",
        &ok
    );
    
    if (!ok) {
        qCInfo(logData) << "用户取消了确认新密码操作";
        return;
    }
    
    // 验证确认密码
    if (newPassword != confirmPassword) {
        QMessageBox::warning(this, "错误", "两次输入的密码不一致，重置失败！");
        return;
    }
    
    // 保存新密码到数据库
    if (m_database->saveSystemConfig("warehouse_password", newPassword)) {
        m_warehousePassword = newPassword;  // 更新内存中的密码
        qCInfo(logData) << "密码重置成功";
        
        // 清空UI中的密码输入框
        ui->lineEdit_old_password->clear();
        ui->lineEdit_new_password->clear();
        ui->lineEdit_confirm_password->clear();
        
        QMessageBox::information(this, "成功", "密码重置成功！\n新密码已生效，请妥善保管。");
    } else {
        qCWarning(logData) << "密码保存失败";
        QMessageBox::critical(this, "错误", "密码保存失败，请查看日志！");
    }
}

void MainWindow::loadPasswordFromDatabase()
{
    qCInfo(logData) << "从数据库加载密码";
    
    // 从数据库加载用户设置的密码（如果存在）
    QString password = m_database->loadSystemConfig("warehouse_password", "");
    m_warehousePassword = password;
    
    if (password.isEmpty()) {
        qCInfo(logData) << "密码加载完成，未设置用户密码，将使用默认密码";
    } else {
        qCInfo(logData) << "密码加载完成，已设置用户密码";
    }
}

QString MainWindow::getWarehousePassword()
{
    // 如果内存中的密码为空，从数据库重新加载
    if (m_warehousePassword.isEmpty()) {
        loadPasswordFromDatabase();
    }
    
    // 返回用户设置的密码（可能为空，表示未设置用户密码）
    return m_warehousePassword;
}

bool MainWindow::validateWarehousePassword(const QString &password)
{
    // 验证密码：接受默认密码或用户设置的密码
    // 1. 首先检查是否为默认密码（底层不可修改密码）
    if (password == DEFAULT_WAREHOUSE_PASSWORD) {
        qCInfo(logData) << "密码验证成功（使用默认密码）";
        return true;
    }
    
    // 2. 检查是否为用户设置的密码
    QString userPassword = getWarehousePassword();
    if (!userPassword.isEmpty() && password == userPassword) {
        qCInfo(logData) << "密码验证成功（使用用户设置的密码）";
        return true;
    }
    
    // 密码验证失败
    qCWarning(logData) << "密码验证失败";
    return false;
}

// AGT滑槽记录相关方法实现
void MainWindow::setupAgtSlotTable()
{
    // 设置4个AGT滑槽记录表格的属性
    QStringList agtSlotHeaders;
    agtSlotHeaders << "滑槽号" << "车型代码" << "车型名称" << "日期时间";

    // 使用自定义委托实现每3行共用同一背景色的交替显示
    AgtSlotTableDelegate *agtSlotDelegate = new AgtSlotTableDelegate(this);
    
    // 实托盘搬入表格
    ui->tableWidget_agt_slot_full_in->setAlternatingRowColors(false);
    ui->tableWidget_agt_slot_full_in->setItemDelegate(agtSlotDelegate);
    ui->tableWidget_agt_slot_full_in->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableWidget_agt_slot_full_in->setSortingEnabled(false);
    ui->tableWidget_agt_slot_full_in->setHorizontalHeaderLabels(agtSlotHeaders);
    ui->tableWidget_agt_slot_full_in->setColumnWidth(0, 100); // 滑槽号
    ui->tableWidget_agt_slot_full_in->setColumnWidth(1, 120); // 车型代码
    ui->tableWidget_agt_slot_full_in->setColumnWidth(2, 150); // 车型名称
    ui->tableWidget_agt_slot_full_in->setColumnWidth(3, 180); // 日期时间
    
    // 实托盘搬出表格
    ui->tableWidget_agt_slot_full_out->setAlternatingRowColors(false);
    ui->tableWidget_agt_slot_full_out->setItemDelegate(agtSlotDelegate);
    ui->tableWidget_agt_slot_full_out->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableWidget_agt_slot_full_out->setSortingEnabled(false);
    ui->tableWidget_agt_slot_full_out->setHorizontalHeaderLabels(agtSlotHeaders);
    ui->tableWidget_agt_slot_full_out->setColumnWidth(0, 100); // 滑槽号
    ui->tableWidget_agt_slot_full_out->setColumnWidth(1, 120); // 车型代码
    ui->tableWidget_agt_slot_full_out->setColumnWidth(2, 150); // 车型名称
    ui->tableWidget_agt_slot_full_out->setColumnWidth(3, 180); // 日期时间
    
    // 空托盘搬入表格
    ui->tableWidget_agt_slot_empty_in->setAlternatingRowColors(false);
    ui->tableWidget_agt_slot_empty_in->setItemDelegate(agtSlotDelegate);
    ui->tableWidget_agt_slot_empty_in->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableWidget_agt_slot_empty_in->setSortingEnabled(false);
    ui->tableWidget_agt_slot_empty_in->setHorizontalHeaderLabels(agtSlotHeaders);
    ui->tableWidget_agt_slot_empty_in->setColumnWidth(0, 100); // 滑槽号
    ui->tableWidget_agt_slot_empty_in->setColumnWidth(1, 120); // 车型代码
    ui->tableWidget_agt_slot_empty_in->setColumnWidth(2, 150); // 车型名称
    ui->tableWidget_agt_slot_empty_in->setColumnWidth(3, 180); // 日期时间
    
    // 空托盘搬出表格
    ui->tableWidget_agt_slot_empty_out->setAlternatingRowColors(false);
    ui->tableWidget_agt_slot_empty_out->setItemDelegate(agtSlotDelegate);
    ui->tableWidget_agt_slot_empty_out->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableWidget_agt_slot_empty_out->setSortingEnabled(false);
    ui->tableWidget_agt_slot_empty_out->setHorizontalHeaderLabels(agtSlotHeaders);
    ui->tableWidget_agt_slot_empty_out->setColumnWidth(0, 100); // 滑槽号
    ui->tableWidget_agt_slot_empty_out->setColumnWidth(1, 120); // 车型代码
    ui->tableWidget_agt_slot_empty_out->setColumnWidth(2, 150); // 车型名称
    ui->tableWidget_agt_slot_empty_out->setColumnWidth(3, 180); // 日期时间
}

void MainWindow::getCurrentShiftTimeRange(QDateTime &startTime, QDateTime &endTime)
{
    // 从数据库加载班次时间设置
    QString dayShiftStartStr = m_database->loadSystemConfig("day_shift_start", "07:15");
    QString dayShiftEndStr = m_database->loadSystemConfig("day_shift_end", "17:30");
    QString nightShiftStartStr = m_database->loadSystemConfig("night_shift_start", "17:30");
    QString nightShiftEndStr = m_database->loadSystemConfig("night_shift_end", "07:15");
    
    // 解析时间字符串
    QTime dayShiftStart = QTime::fromString(dayShiftStartStr, "HH:mm");
    QTime dayShiftEnd = QTime::fromString(dayShiftEndStr, "HH:mm");
    QTime nightShiftStart = QTime::fromString(nightShiftStartStr, "HH:mm");
    QTime nightShiftEnd = QTime::fromString(nightShiftEndStr, "HH:mm");
    
    // 如果解析失败，使用默认值
    if (!dayShiftStart.isValid()) dayShiftStart = QTime(7, 15);
    if (!dayShiftEnd.isValid()) dayShiftEnd = QTime(17, 30);
    if (!nightShiftStart.isValid()) nightShiftStart = QTime(17, 30);
    if (!nightShiftEnd.isValid()) nightShiftEnd = QTime(7, 15);
    
    QDateTime now = QDateTime::currentDateTime();
    QTime currentTime = now.time();
    QDate currentDate = now.date();
    
    // 判断当前是早班还是晚班
    bool isDayShift = false;
    
    // 如果晚班是跨天的（结束时间小于开始时间），需要特殊处理
    if (nightShiftEnd < nightShiftStart) {
        // 晚班跨天：从nightShiftStart到第二天的nightShiftEnd
        // 如果当前时间在nightShiftStart之后，或者当前时间在nightShiftEnd之前，则是晚班
        if (currentTime >= nightShiftStart || currentTime < nightShiftEnd) {
            isDayShift = false;  // 晚班
        } else {
            isDayShift = true;   // 早班
        }
    } else {
        // 晚班不跨天（理论上不应该，但处理一下）
        if (currentTime >= dayShiftStart && currentTime < dayShiftEnd) {
            isDayShift = true;   // 早班
        } else {
            isDayShift = false;  // 晚班
        }
    }
    
    // 计算当前班次的时间范围
    if (isDayShift) {
        // 早班：当天dayShiftStart到dayShiftEnd
        startTime = QDateTime(currentDate, dayShiftStart);
        endTime = QDateTime(currentDate, dayShiftEnd);
    } else {
        // 晚班：需要处理跨天情况
        if (nightShiftEnd < nightShiftStart) {
            // 跨天：从昨天的nightShiftStart到今天（或明天）的nightShiftEnd
            if (currentTime >= nightShiftStart) {
                // 当前时间在nightShiftStart之后，说明是今天的晚班开始
                startTime = QDateTime(currentDate, nightShiftStart);
                endTime = QDateTime(currentDate.addDays(1), nightShiftEnd);
            } else {
                // 当前时间在nightShiftEnd之前，说明是昨天的晚班延续到今天
                startTime = QDateTime(currentDate.addDays(-1), nightShiftStart);
                endTime = QDateTime(currentDate, nightShiftEnd);
            }
        } else {
            // 不跨天（理论上不应该）
            startTime = QDateTime(currentDate, nightShiftStart);
            endTime = QDateTime(currentDate, nightShiftEnd);
        }
    }
    
    qCInfo(logData) << QString("当前班次时间范围: %1 到 %2 (%3)")
                   .arg(startTime.toString("yyyy-MM-dd HH:mm:ss"))
                   .arg(endTime.toString("yyyy-MM-dd HH:mm:ss"))
                   .arg(isDayShift ? "早班" : "晚班");
}

bool MainWindow::getCurrentShift()
{
    // 从数据库加载班次时间设置
    QString dayShiftStartStr = m_database->loadSystemConfig("day_shift_start", "07:15");
    QString dayShiftEndStr = m_database->loadSystemConfig("day_shift_end", "17:30");
    QString nightShiftStartStr = m_database->loadSystemConfig("night_shift_start", "17:30");
    QString nightShiftEndStr = m_database->loadSystemConfig("night_shift_end", "07:15");
    
    // 解析时间字符串
    QTime dayShiftStart = QTime::fromString(dayShiftStartStr, "HH:mm");
    QTime dayShiftEnd = QTime::fromString(dayShiftEndStr, "HH:mm");
    QTime nightShiftStart = QTime::fromString(nightShiftStartStr, "HH:mm");
    QTime nightShiftEnd = QTime::fromString(nightShiftEndStr, "HH:mm");
    
    // 如果解析失败，使用默认值
    if (!dayShiftStart.isValid()) dayShiftStart = QTime(7, 15);
    if (!dayShiftEnd.isValid()) dayShiftEnd = QTime(17, 30);
    if (!nightShiftStart.isValid()) nightShiftStart = QTime(17, 30);
    if (!nightShiftEnd.isValid()) nightShiftEnd = QTime(7, 15);
    
    QDateTime now = QDateTime::currentDateTime();
    QTime currentTime = now.time();
    
    // 判断当前是早班还是晚班
    bool isDayShift = false;
    
    // 如果晚班是跨天的（结束时间小于开始时间），需要特殊处理
    if (nightShiftEnd < nightShiftStart) {
        // 晚班跨天：从nightShiftStart到第二天的nightShiftEnd
        // 如果当前时间在nightShiftStart之后，或者当前时间在nightShiftEnd之前，则是晚班
        if (currentTime >= nightShiftStart || currentTime < nightShiftEnd) {
            isDayShift = false;  // 晚班
        } else {
            isDayShift = true;   // 早班
        }
    } else {
        // 晚班不跨天（理论上不应该，但处理一下）
        if (currentTime >= dayShiftStart && currentTime < dayShiftEnd) {
            isDayShift = true;   // 早班
        } else {
            isDayShift = false;  // 晚班
        }
    }
    
    return isDayShift;
}

void MainWindow::checkShiftChange()
{
    // 获取当前班次
    bool currentShift = getCurrentShift();
    
    // 如果班次发生变化
    if (currentShift != m_currentShiftIsDayShift) {
        qCInfo(logData) << QString("检测到班次切换: %1 -> %2")
                       .arg(m_currentShiftIsDayShift ? "早班" : "晚班")
                       .arg(currentShift ? "早班" : "晚班");
        
        // 更新保存的班次
        m_currentShiftIsDayShift = currentShift;
        
        // 清空并刷新所有依赖班次时间范围的表格数据
        qCInfo(logData) << "班次切换，清空并刷新所有表格数据";
        
        // 1. 刷新电泳数据记录表格（ED2和ED3）- 只显示当前班次的记录
        refreshTrayRecordsForCurrentShift();
        
        // 2. 更新ED2统计表格（基于当前班次时间范围）
        updateED2StatisticsTable();
        
        // 3. 更新ED3统计表格（基于当前班次时间范围）
        updateED3StatisticsTable();
        
        // 4. 更新AGT滑槽记录表格（只显示当前班次的记录）
        loadAgtSlotRecordsFromDatabase();
        
        // 5. 更新总装记录表格（只显示当前班次的记录）
        loadAssemblyRecordsFromDatabase();
        
        // 6. 更新总装引取表格（基于当前班次时间范围）
        updateAssemblyPickupTable();
        
        qCInfo(logData) << "所有表格数据已刷新完成";
    }
}

void MainWindow::onShiftCheckTimerTimeout()
{
    // 检测班次切换
    checkShiftChange();
}

void MainWindow::loadAgtSlotRecordsFromDatabase()
{
    qCInfo(logData) << "从数据库加载当前班次AGT滑槽记录";
    
    // 获取当前班次的时间范围
    QDateTime startTime, endTime;
    getCurrentShiftTimeRange(startTime, endTime);
    
    // 只加载当前班次的记录
    QList<AgtSlotRecord> records = m_database->loadAgtSlotRecordsByTimeRange(startTime, endTime);
    
    // 清空表格
    ui->tableWidget_agt_slot_full_in->setRowCount(0);
    ui->tableWidget_agt_slot_full_out->setRowCount(0);
    ui->tableWidget_agt_slot_empty_in->setRowCount(0);
    ui->tableWidget_agt_slot_empty_out->setRowCount(0);
    
    // 填充数据：数据库 ORDER BY record_time ASC，每条 insertRow(0)，结果最新在上（与实时插入一致）
    for (const AgtSlotRecord &record : records) {
        addAgtSlotRecordToTable(record);
    }
    
    qCInfo(logData) << QString("加载了%1条当前班次AGT滑槽记录").arg(records.size());
}

void MainWindow::addAgtSlotRecordToTable(const AgtSlotRecord &record)
{
    // 根据状态选择对应的表格
    QTableWidget *targetTable = nullptr;
    if (record.status == "实托盘搬入") {
        targetTable = ui->tableWidget_agt_slot_full_in;
    } else if (record.status == "实托盘搬出") {
        targetTable = ui->tableWidget_agt_slot_full_out;
    } else if (record.status == "空托盘搬入") {
        targetTable = ui->tableWidget_agt_slot_empty_in;
    } else if (record.status == "空托盘搬出") {
        targetTable = ui->tableWidget_agt_slot_empty_out;
    } else {
        // 未知状态，跳过
        qCWarning(logData) << QString("未知的AGT滑槽记录状态: %1").arg(record.status);
        return;
    }
    
    // 插入到表格最前面（第一行）
    int row = 0;
    targetTable->insertRow(row);
    
    // 滑槽号
    targetTable->setItem(row, 0, new QTableWidgetItem(QString::number(record.slotNumber)));
    
    // 车型代码
    targetTable->setItem(row, 1, new QTableWidgetItem(record.modelCode));
    
    // 车型名称
    targetTable->setItem(row, 2, new QTableWidgetItem(record.modelName));
    
    // 日期时间
    QString timeStr = record.recordTime.toString("yyyy-MM-dd hh:mm:ss");
    targetTable->setItem(row, 3, new QTableWidgetItem(timeStr));
}

void MainWindow::saveAgtSlotRecordToDatabase(const AgtSlotRecord &record)
{
    if (m_database->saveAgtSlotRecord(record)) {
        qCInfo(logData) << QString("AGT滑槽记录已保存 - 车型代码:%1, 车型名称:%2, 状态:%3, 时间:%4")
                        .arg(record.modelCode).arg(record.modelName)
                        .arg(record.status).arg(record.recordTime.toString("yyyy-MM-dd hh:mm:ss"));
    } else {
        qCWarning(logData) << "AGT滑槽记录保存失败";
    }
}

// 总装记录相关方法实现
void MainWindow::setupAssemblyTable()
{
    // 设置总装记录表格属性
    ui->tableWidget_assembly->setAlternatingRowColors(true);
    ui->tableWidget_assembly->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableWidget_assembly->setSortingEnabled(false);  // 禁用排序，使用筛选功能
    
    // 设置总装记录表头
    QStringList assemblyHeaders;
    assemblyHeaders << "车型代码" << "车型名称" << "日期";
    ui->tableWidget_assembly->setHorizontalHeaderLabels(assemblyHeaders);
    
    // 设置总装记录表格列宽
    ui->tableWidget_assembly->setColumnWidth(0, 120); // 车型代码
    ui->tableWidget_assembly->setColumnWidth(1, 150); // 车型名称
    ui->tableWidget_assembly->setColumnWidth(2, 150); // 日期
    
    // 设置总装引取表格属性
    ui->tableWidget_assembly_pickup->setAlternatingRowColors(true);
    ui->tableWidget_assembly_pickup->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableWidget_assembly_pickup->setSortingEnabled(false);  // 禁用排序
    
    // 设置总装引取表头
    QStringList pickupHeaders;
    pickupHeaders << "车型名称" << "引取数量/台" << "空实交换次数";
    ui->tableWidget_assembly_pickup->setHorizontalHeaderLabels(pickupHeaders);
    
    // 设置总装引取表格列宽
    ui->tableWidget_assembly_pickup->setColumnWidth(0, 200); // 车型名称
    ui->tableWidget_assembly_pickup->setColumnWidth(1, 150); // 引取数量/台
    ui->tableWidget_assembly_pickup->setColumnWidth(2, 150); // 空实交换次数
    
    // 设置总装记录列表和引取区域的布局比例（总装记录列表占40%，引取区域占60%）
    // 使用setStretch方法设置布局比例
    ui->horizontalLayout_assembly_main->setStretch(0, 2);  // 总装记录列表（索引0）占2份
    ui->horizontalLayout_assembly_main->setStretch(1, 3);  // 总装引取区域（索引1）占3份
}

void MainWindow::loadAssemblyRecordsFromDatabase()
{
    qCInfo(logData) << "从数据库加载总装记录（只加载当前班次）";
    
    // 获取当前班次的时间范围（使用保存的班次时间设置）
    QDateTime startTime, endTime;
    getCurrentShiftTimeRange(startTime, endTime);
    
    // 清空表格
    ui->tableWidget_assembly->setRowCount(0);
    
    // 只加载当前班次的记录
    QList<AssemblyRecord> records = m_database->loadAssemblyRecordsByTimeRange(startTime, endTime);
    
    for (const AssemblyRecord &record : records) {
        addAssemblyRecordToTable(record);
    }
    
    qCInfo(logData) << QString("加载了%1条当前班次的总装记录").arg(records.size());
    
    // 更新汇总统计车型下拉框
    updateSummaryModelComboBox();
    
    // 更新汇总统计
    updateAssemblySummary();
    
    // 更新总装引取表格
    updateAssemblyPickupTable();
}

void MainWindow::addAssemblyRecordToTable(const AssemblyRecord &record)
{
    // 获取当前班次的时间范围（使用保存的班次时间设置）
    QDateTime startTime, endTime;
    getCurrentShiftTimeRange(startTime, endTime);
    
    // 如果记录时间不在当前班次范围内，不添加到表格显示
    if (record.recordDateTime < startTime || record.recordDateTime > endTime) {
        qCDebug(logData) << QString("总装记录不在当前班次范围内，不显示 - 时间: %1, 班次范围: %2 到 %3")
                        .arg(record.recordDateTime.toString("yyyy-MM-dd HH:mm:ss"))
                        .arg(startTime.toString("yyyy-MM-dd HH:mm:ss"))
                        .arg(endTime.toString("yyyy-MM-dd HH:mm:ss"));
        return;
    }
    
    // 插入到表格最前面（第一行）
    int row = 0;
    ui->tableWidget_assembly->insertRow(row);
    
    // 车型代码
    ui->tableWidget_assembly->setItem(row, 0, new QTableWidgetItem(record.modelCode));
    
    // 车型名称
    ui->tableWidget_assembly->setItem(row, 1, new QTableWidgetItem(record.modelName));
    
    // 日期时间（格式化为 yyyy-MM-dd hh:mm:ss）
    QString dateTimeStr = record.recordDateTime.toString("yyyy-MM-dd hh:mm:ss");
    ui->tableWidget_assembly->setItem(row, 2, new QTableWidgetItem(dateTimeStr));
    
    // 检查筛选条件，如果新行不符合筛选条件则隐藏
    QMap<int, QString> *filters = getFiltersForTable(ui->tableWidget_assembly);
    if (filters && !filters->isEmpty()) {
        bool shouldShow = true;
        for (auto it = filters->begin(); it != filters->end(); ++it) {
            int filterColumn = it.key();
            QString filterVal = it.value();
            QTableWidgetItem *item = ui->tableWidget_assembly->item(row, filterColumn);
            if (item) {
                QString cellValue = item->text();
                // 如果是日期时间列，提取日期部分进行比较
                if (isDateTimeColumn(ui->tableWidget_assembly, filterColumn)) {
                    cellValue = extractDateFromDateTime(cellValue);
                }
                if (cellValue != filterVal) {
                    shouldShow = false;
                    break;
                }
            } else {
                if (!filterVal.isEmpty()) {
                    shouldShow = false;
                    break;
                }
            }
        }
        ui->tableWidget_assembly->setRowHidden(row, !shouldShow);
    }
    
    // 更新汇总统计车型下拉框（如果有新车型）
    updateSummaryModelComboBox();
    
    // 如果已执行搜索，更新汇总统计
    if (m_summarySearchPerformed) {
    updateAssemblySummary();
    }
    
    // 更新总装引取表格
    updateAssemblyPickupTable();
}

void MainWindow::updateAssemblySummary()
{
    QTableWidget *table = ui->tableWidget_assembly;
    int dateColumn = 2;  // 日期列索引
    int modelColumn = 1;  // 车型名称列索引
    
    int resultCount = 0;
    
    // 如果已执行搜索，根据筛选条件计算数量
    if (m_summarySearchPerformed) {
        for (int row = 0; row < table->rowCount(); ++row) {
            QTableWidgetItem *dateItem = table->item(row, dateColumn);
            QTableWidgetItem *modelItem = table->item(row, modelColumn);
            
            if (!dateItem) continue;
            
            // 解析日期时间字符串
            QString dateTimeStr = dateItem->text();
            QDateTime recordDateTime = QDateTime::fromString(dateTimeStr, "yyyy-MM-dd hh:mm:ss");
            if (!recordDateTime.isValid()) {
                // 尝试24小时制格式
                recordDateTime = QDateTime::fromString(dateTimeStr, "yyyy-MM-dd HH:mm:ss");
                }
            if (!recordDateTime.isValid()) {
                // 尝试只包含日期的格式
                recordDateTime = QDateTime::fromString(dateTimeStr, "yyyy-MM-dd");
            }
            
            bool matches = true;
            
            // 检查日期时间范围
            if (m_summaryStartTime.isValid() && m_summaryEndTime.isValid()) {
                if (!recordDateTime.isValid() || 
                    recordDateTime < m_summaryStartTime || 
                    recordDateTime > m_summaryEndTime) {
                    matches = false;
                }
            } else if (m_summaryStartTime.isValid()) {
                if (!recordDateTime.isValid() || recordDateTime < m_summaryStartTime) {
                    matches = false;
                }
            } else if (m_summaryEndTime.isValid()) {
                if (!recordDateTime.isValid() || recordDateTime > m_summaryEndTime) {
                    matches = false;
                }
            }
            
            // 检查车型筛选
            if (matches && !m_summaryModelFilter.isEmpty()) {
                if (!modelItem || modelItem->text() != m_summaryModelFilter) {
                    matches = false;
                }
            }
            
            if (matches) {
                resultCount++;
            }
        }
    }
    
    // 更新汇总标签（只显示搜索结果数量）
    ui->label_summary_result->setText(QString("搜索结果: %1").arg(resultCount));
}

void MainWindow::updateSummaryModelComboBox()
{
    // 从ModelManager获取所有车型（使用最新的车型名称）
    QList<ModelManager::ModelInfo> models = m_modelManager->getAllModels();
    QSet<QString> uniqueModels;
    
    // 从ModelManager获取车型名称
    for (const auto &model : models) {
        if (!model.name.isEmpty()) {
            uniqueModels.insert(model.name);
        }
    }
    
    // 更新下拉框
    ui->comboBox_summary_filter_model->clear();
    ui->comboBox_summary_filter_model->addItem("全部", "");  // 添加"全部"选项，值为空字符串
    
    QStringList sortedModels = uniqueModels.values();
    sortedModels.sort();
    for (const QString &model : sortedModels) {
        ui->comboBox_summary_filter_model->addItem(model, model);
    }
    
    // 设置下拉框的最小宽度，确保能显示长车型名称
    ui->comboBox_summary_filter_model->setMinimumWidth(200);
    // 设置下拉框的sizePolicy，允许水平扩展
    ui->comboBox_summary_filter_model->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void MainWindow::updateAssemblyModelComboBox()
{
    // 从ModelManager获取所有车型
    QList<ModelManager::ModelInfo> models = m_modelManager->getAllModels();
    
    // 更新下拉框
    ui->comboBox_assembly_model->clear();
    ui->comboBox_assembly_model->addItem("请选择车型", "");  // 添加默认选项
    
    // 按车型名称排序
    QList<ModelManager::ModelInfo> sortedModels = models;
    std::sort(sortedModels.begin(), sortedModels.end(), 
              [](const ModelManager::ModelInfo &a, const ModelManager::ModelInfo &b) {
                  return a.name < b.name;
              });
    
    // 添加车型到下拉框（显示车型名称，存储车型代码）
    for (const auto &model : sortedModels) {
        ui->comboBox_assembly_model->addItem(model.name, model.code);
    }
    
    // 设置下拉框的最小宽度
    ui->comboBox_assembly_model->setMinimumWidth(150);
}

void MainWindow::onSummarySearchClicked()
{
    // 获取开始时间和结束时间
    m_summaryStartTime = ui->dateTimeEdit_summary_start->dateTime();
    m_summaryEndTime = ui->dateTimeEdit_summary_end->dateTime();
    
    // 验证时间范围
    if (m_summaryStartTime.isValid() && m_summaryEndTime.isValid()) {
        if (m_summaryStartTime > m_summaryEndTime) {
            QMessageBox::warning(this, "提示", "开始时间不能晚于结束时间！");
            return;
        }
    }
    
    // 获取车型筛选
    int index = ui->comboBox_summary_filter_model->currentIndex();
    if (index >= 0) {
        m_summaryModelFilter = ui->comboBox_summary_filter_model->currentData().toString();
    } else {
        m_summaryModelFilter = "";
    }
    
    // 标记已执行搜索
    m_summarySearchPerformed = true;
    
    // 更新汇总统计
    updateAssemblySummary();
}

void MainWindow::onSummaryFilterCleared()
{
    // 清除时间筛选，重置为前一天和当前时间
    QDateTime now = QDateTime::currentDateTime();
    QDateTime yesterday = now.addDays(-1);  // 前一天
    ui->dateTimeEdit_summary_start->setDateTime(yesterday);
    ui->dateTimeEdit_summary_end->setDateTime(now);
    m_summaryStartTime = QDateTime();
    m_summaryEndTime = QDateTime();
    
    // 清除车型筛选
    ui->comboBox_summary_filter_model->setCurrentIndex(0);  // 设置为"全部"
    m_summaryModelFilter = "";
    
    // 清除搜索标记
    m_summarySearchPerformed = false;
    
    // 更新汇总统计
    updateAssemblySummary();
}

void MainWindow::saveAssemblyRecordToDatabase(const AssemblyRecord &record)
{
    if (m_database->saveAssemblyRecord(record)) {
        qCInfo(logData) << QString("总装记录已保存 - 车型代码:%1, 车型名称:%2, 日期时间:%3")
                        .arg(record.modelCode).arg(record.modelName).arg(record.recordDateTime.toString("yyyy-MM-dd hh:mm:ss"));
    } else {
        qCWarning(logData) << "总装记录保存失败";
    }
}

// 新协议数据处理
void MainWindow::onNewProtocolDataParsed(const QByteArray &agtSlots, const QList<unsigned int> &agtModelCodes,
                                         unsigned char ed2Status, unsigned int ed2EntryModelCode, unsigned int ed2ExitModelCode,
                                         unsigned char ed3Status, unsigned int ed3EntryModelCode, unsigned int ed3ExitModelCode,
                                         unsigned char assemblyStatus, unsigned int assembly1ModelCode, unsigned int assembly2ModelCode, unsigned int assembly3ModelCode,
                                         const QString &timestamp)
{
    qCInfo(logData) << QString("新协议数据解析 - AGT滑槽:%1, ED2:0x%2, ED3:0x%3, 总装:0x%4")
                    .arg(QString(agtSlots.toHex(' ').toUpper()))
                    .arg(ed2Status, 2, 16, QChar('0'))
                    .arg(ed3Status, 2, 16, QChar('0'))
                    .arg(assemblyStatus, 2, 16, QChar('0'));
    
    QDateTime recordTime = QDateTime::fromString(timestamp, "yyyy-MM-dd hh:mm:ss");
    
    // 1. 处理AGT滑槽记录（字节5-10，索引4-9）
    // 每个字节4种状态：1=实托盘搬入，2=实托盘搬出，4=空托盘搬入，8=空托盘搬出
    // 如果状态字节为0x00，则不处理对应的车型代码
    // 状态去重：如果状态不为0且与上一次相同，则跳过；状态为0时重置标志
    for (int i = 0; i < agtSlots.size() && i < 6; i++) {
        unsigned char slotStatus = static_cast<unsigned char>(agtSlots.at(i));
        
        // 确保索引有效
        if (i >= m_lastAgtSlotStatuses.size()) {
            m_lastAgtSlotStatuses.append(0);
        }
        
        // 如果当前状态为0，重置上一次状态为0，允许下次处理
        if (slotStatus == 0x00) {
            m_lastAgtSlotStatuses[i] = 0;
            continue;  // 状态字节为0，无操作，跳过（不处理对应的车型代码）
        }
        
        // 如果当前状态不为0，且与上一次状态相同，则跳过（避免重复处理）
        if (slotStatus == m_lastAgtSlotStatuses[i]) {
            qCDebug(logData) << QString("AGT滑槽%1 - 状态0x%2与上一次相同，跳过处理（去重）")
                            .arg(i + 1).arg(slotStatus, 2, 16, QChar('0')).toUpper();
            continue;
        }
        
        // 状态发生变化（从0变为非0，或从非0变为另一个非0值），更新上一次状态并处理
        m_lastAgtSlotStatuses[i] = slotStatus;
        
        // 状态字节不为0，先解析对应的车型代码
        unsigned int modelCode = 0;
        if (i < agtModelCodes.size()) {
            modelCode = agtModelCodes[i];
        }
        
        // 如果车型代码为0，跳过
        if (modelCode == 0) {
            qCWarning(logData) << QString("AGT滑槽%1 - 状态字节不为0，但车型代码为0，跳过").arg(i + 1);
            continue;
        }
        
        // 将车型代码转换为十进制字符串（例如：0x1234 -> "4660"）
        // 注意：车型管理界面保存的车型代码为10进制，所以需要转换为10进制去匹配
        QString modelCodeStr = QString::number(modelCode, 10);
        QString modelCodeHexStr = QString::number(modelCode, 16).toUpper();  // 用于日志显示
        
        // 对比是否是车型管理保存的车型代码（使用十进制格式匹配）
        if (!m_modelManager->hasModel(modelCodeStr)) {
            // 如果不存在，就跳过
            qCWarning(logData) << QString("AGT滑槽%1 - 车型代码0x%2(%3)不在车型管理中，跳过")
                              .arg(i + 1).arg(modelCodeHexStr).arg(modelCodeStr);
            continue;
        }
        
        // 如果存在，获取车型信息
        ModelManager::ModelInfo modelInfo = m_modelManager->getModelInfo(modelCodeStr);
        QString modelName = modelInfo.name;
        
        qCInfo(logData) << QString("AGT滑槽%1 - 车型代码:0x%2(%3), 车型名称:%4, 状态字节:0x%5")
                       .arg(i + 1).arg(modelCodeHexStr).arg(modelCodeStr).arg(modelName)
                       .arg(slotStatus, 2, 16, QChar('0')).toUpper();
        
        // 解析状态位（可能同时有多个状态）
        QStringList statusList;
        if (slotStatus & 0x01) statusList << "实托盘搬入";
        if (slotStatus & 0x02) statusList << "实托盘搬出";
        if (slotStatus & 0x04) statusList << "空托盘搬入";
        if (slotStatus & 0x08) statusList << "空托盘搬出";
        
        // 根据滑槽索引计算滑槽号（1001, 1002, 1003, 1101, 1102, 1103）
        int slotNumber = 0;
        if (i < 3) {
            // 前3个滑槽：1001, 1002, 1003
            slotNumber = 1001 + i;
        } else {
            // 后3个滑槽：1101, 1102, 1103
            slotNumber = 1101 + (i - 3);
        }
        
        // 对于每个状态，创建AGT滑槽记录
        for (const QString &status : statusList) {
            AgtSlotRecord agtRecord;
            agtRecord.slotNumber = slotNumber;
            agtRecord.modelCode = modelCodeStr;
            agtRecord.modelName = modelName;
            agtRecord.status = status;
            agtRecord.recordTime = recordTime;
            
            // 保存到数据库并添加到表格
            saveAgtSlotRecordToDatabase(agtRecord);
            
            // 只显示当前班次的记录
            QDateTime shiftStart, shiftEnd;
            getCurrentShiftTimeRange(shiftStart, shiftEnd);
            
            // 如果记录时间在当前班次范围内，才添加到表格
            if (agtRecord.recordTime >= shiftStart && agtRecord.recordTime <= shiftEnd) {
                addAgtSlotRecordToTable(agtRecord);
            }
            
            qCInfo(logData) << QString("AGT滑槽记录已创建 - 滑槽号:%1, 车型代码:0x%2(%3), 车型名称:%4, 状态:%5, 时间:%6")
                           .arg(slotNumber).arg(modelCodeHexStr).arg(modelCodeStr).arg(modelName).arg(status)
                           .arg(recordTime.toString("yyyy-MM-dd hh:mm:ss"));
            
            // 发送AGT滑槽记录到服务端
            sendAgtSlotRecordToServer(agtRecord, i + 1);
            
            // 更新库区数据：当状态为"空托盘搬入"时，空托盘数量-1
            if (status == "空托盘搬入") {
                updateWarehouseOnAgtEmptyTrayIn(modelName);
            }
        }
    }
    
    // 2. 处理ED2状态（字节11，索引10）
    // 1=入口（进入），2=出口（取出），3=同时入口出口（优先处理取出，再处理进入）
    // 如果状态字节为0x00，则不处理ED2的车型代码
    // 状态去重：如果状态不为0且与上一次相同，则跳过；状态为0时重置标志
    if (ed2Status == 0x00) {
        // 如果当前状态为0，重置上一次状态为0，允许下次处理
        m_lastEd2Status = 0;
    } else if (ed2Status == m_lastEd2Status) {
        // 如果当前状态不为0，且与上一次状态相同，则跳过（避免重复处理）
        qCDebug(logData) << QString("ED2状态 - 状态0x%1与上一次相同，跳过处理（去重）")
                        .arg(ed2Status, 2, 16, QChar('0')).toUpper();
    } else {
        // 状态发生变化（从0变为非0，或从非0变为另一个非0值），更新上一次状态并处理
        m_lastEd2Status = ed2Status;
        // 如果状态是3（同时进入取出），优先处理取出，然后再处理进入
        // 因为进入会导致ED的托盘会往前移动
        if (ed2Status == 0x03) {
            // 先处理出口（取出）
            if (ed2ExitModelCode > 0) {
                // 将车型代码转换为十进制字符串（例如：0x1234 -> "4660"）
                // 注意：车型管理界面保存的车型代码为10进制，所以需要转换为10进制去匹配
                QString modelCodeStr = QString::number(ed2ExitModelCode, 10);
                QString modelCodeHexStr = QString::number(ed2ExitModelCode, 16).toUpper();  // 用于日志显示
                if (m_modelManager->hasModel(modelCodeStr)) {
                    ModelManager::ModelInfo modelInfo = m_modelManager->getModelInfo(modelCodeStr);
                    
                    // 在取出之前，先从可视化界面获取位置数据，检查所有异常位置是否有addEmptyTray标志
                    // 注意：需要检查所有异常位置，而不仅仅是目标车型，因为removeDataAtExitWithModelMatch可能会先出掉其他异常车型
                    // 优先从可视化界面获取，因为可视化界面是最新的数据
                    QList<PositionData> ed2Positions = ui->ed2LineWidget->getPositionData();
                    for (const PositionData &pos : ed2Positions) {
                        if (pos.status == "异常" && pos.addEmptyTray && !pos.isEmpty) {
                            m_ed2ExitAddEmptyTrayMap[pos.modelType] = true;
                            qCInfo(logData) << QString("ED2位置%1的异常车型%2设置了addEmptyTray标志（从可视化界面获取）").arg(pos.position).arg(pos.modelType);
                        }
                    }
                    // 如果可视化界面没有，再从数据库加载作为备份
                    QList<PositionData> ed2DbPositions = m_database->loadPositionData("ED2");
                    for (const PositionData &pos : ed2DbPositions) {
                        if (pos.status == "异常" && pos.addEmptyTray && !pos.isEmpty) {
                            // 如果映射中还没有，才添加（可视化界面优先）
                            if (!m_ed2ExitAddEmptyTrayMap.contains(pos.modelType)) {
                                m_ed2ExitAddEmptyTrayMap[pos.modelType] = true;
                                qCInfo(logData) << QString("ED2位置%1的异常车型%2设置了addEmptyTray标志（从数据库获取）").arg(pos.position).arg(pos.modelType);
                            }
                        }
                    }
                    
                    // 从可视化界面移除（会自动发出dataExitedWithStatus信号，触发onED2DataExitedWithStatus创建记录）
                    bool removed = ui->ed2LineWidget->removeDataAtExitWithModelMatch(modelInfo.name);
                    
                    if (removed) {
                        // removeDataAtExitWithModelMatch会自动发出dataExitedWithStatus信号
                        // 该信号会触发onED2DataExitedWithStatus槽函数，自动创建记录和更新库区
                        // 所以这里不需要再手动创建记录和更新库区
                        qCInfo(logData) << QString("ED2出口（取出）已处理 - 车型代码:0x%1(%2), 车型名称:%3（由信号自动创建记录）")
                                       .arg(modelCodeHexStr).arg(modelCodeStr).arg(modelInfo.name);
                    } else {
                        // 匹配失败，检查是否有正常状态的车型（但不匹配）
                        // 从ED2可视化界面获取位置数据，查找第一个正常状态的车型
                        QList<PositionData> ed2Positions = ui->ed2LineWidget->getPositionData();
                        
                        QString actualModelName = "";
                        int quantity = 0;
                        
                        // 查找ED2中第一个正常状态的车型
                        for (const PositionData &pos : ed2Positions) {
                            if (!pos.isEmpty && pos.status == "正常") {
                                actualModelName = pos.modelType;
                                quantity = pos.quantity;
                                break;
                            }
                        }
                        
                        if (!actualModelName.isEmpty()) {
                            // 找到了正常状态的车型，但不匹配，创建记录，状态为"出口车型不匹配"
                            qCWarning(logData) << QString("ED2出口车型不匹配 - 指令车型:%1, 实际车型:%2")
                                               .arg(modelInfo.name).arg(actualModelName);
                            
                            // 创建记录
                            DataModel::TrayRecord mismatchRecord;
                            mismatchRecord.recordTime = recordTime;
                            mismatchRecord.lineName = "ED2生产线";
                            mismatchRecord.position = "出口";
                            mismatchRecord.trayType = "满托盘";
                            mismatchRecord.modelType = modelInfo.name;  // 使用指令车型
                            mismatchRecord.operation = "物品取出";
                            
                            // 设置状态为"出口车型不匹配"
                            QString statusKey = QString("%1|%2|%3")
                                              .arg(mismatchRecord.recordTime.toString("yyyy-MM-dd hh:mm:ss"))
                                              .arg(mismatchRecord.modelType)
                                              .arg(mismatchRecord.operation);
                            m_ed2RecordStatusMap[statusKey] = "出口车型不匹配";
                            m_ed2ExitStatus = "出口车型不匹配";
                            m_dataModel->addRecord(mismatchRecord);
                            
                            qCInfo(logData) << QString("已添加ED2出口车型不匹配记录 - 指令车型: %1, 实际车型: %2")
                                           .arg(modelInfo.name).arg(actualModelName);
                            
                            // 保存位置数据到数据库
                            savePositionDataToDatabase();
                        } else {
                            qCWarning(logData) << QString("ED2出口 - 未找到匹配的车型: %1").arg(modelInfo.name);
                        }
                    }
                } else {
                    qCWarning(logData) << QString("ED2出口 - 车型代码0x%1(%2)不在车型管理中，跳过")
                                      .arg(modelCodeHexStr).arg(modelCodeStr);
                }
            }
            
            // 再处理入口（进入）
            if (ed2EntryModelCode > 0) {
                // 将车型代码转换为十进制字符串（例如：0x1234 -> "4660"）
                // 注意：车型管理界面保存的车型代码为10进制，所以需要转换为10进制去匹配
                QString modelCodeStr = QString::number(ed2EntryModelCode, 10);
                QString modelCodeHexStr = QString::number(ed2EntryModelCode, 16).toUpper();  // 用于日志显示
                if (m_modelManager->hasModel(modelCodeStr)) {
                    ModelManager::ModelInfo modelInfo = m_modelManager->getModelInfo(modelCodeStr);
                    
                    // 创建ED2记录
                    DataModel::TrayRecord record;
                    record.recordTime = recordTime;
                    record.lineName = "ED2生产线";
                    record.position = "入口";
                    record.trayType = "满托盘";
                    record.modelType = modelInfo.name;
                    record.operation = "送入";
                    
                    m_dataModel->addRecord(record);
                    
                    // 更新可视化界面（进入会导致托盘往前移动）
                    ui->ed2LineWidget->addDataAtEntry(modelInfo.name, modelInfo.quantity, modelInfo.color);
                    // 更新库区管理：ED线+1
                    updateWarehouseOnEntry(modelInfo.name);
                    savePositionDataToDatabase();
                    // 更新统计表格（入口时ED线数量增加）
                    updateED2StatisticsTable();
                    checkAndRemoveAbnormalExit("ED2");
                    
                    qCInfo(logData) << QString("ED2入口（进入）已处理 - 车型代码:0x%1(%2), 车型名称:%3")
                                   .arg(modelCodeHexStr).arg(modelCodeStr).arg(modelInfo.name);
                } else {
                    qCWarning(logData) << QString("ED2入口 - 车型代码0x%1(%2)不在车型管理中，跳过")
                                      .arg(QString::number(ed2EntryModelCode, 16).toUpper())
                                      .arg(QString::number(ed2EntryModelCode, 10));
                }
            }
        } else if (ed2Status == 0x01) {
            // 状态1：处理进入
            if (ed2EntryModelCode > 0) {
                // 将车型代码转换为十进制字符串（例如：0x1234 -> "4660"）
                // 注意：车型管理界面保存的车型代码为10进制，所以需要转换为10进制去匹配
                QString modelCodeStr = QString::number(ed2EntryModelCode, 10);
                QString modelCodeHexStr = QString::number(ed2EntryModelCode, 16).toUpper();  // 用于日志显示
                if (m_modelManager->hasModel(modelCodeStr)) {
                    ModelManager::ModelInfo modelInfo = m_modelManager->getModelInfo(modelCodeStr);
                    
                    // 创建ED2记录
                    DataModel::TrayRecord record;
                    record.recordTime = recordTime;
                    record.lineName = "ED2生产线";
                    record.position = "入口";
                    record.trayType = "满托盘";
                    record.modelType = modelInfo.name;
                    record.operation = "送入";
                    
                    m_dataModel->addRecord(record);
                    
                    // 更新可视化界面
                    ui->ed2LineWidget->addDataAtEntry(modelInfo.name, modelInfo.quantity, modelInfo.color);
                    // 更新库区管理：ED线+1
                    updateWarehouseOnEntry(modelInfo.name);
                    savePositionDataToDatabase();
                    // 更新统计表格（入口时ED线数量增加）
                    updateED2StatisticsTable();
                    checkAndRemoveAbnormalExit("ED2");
                    
                    qCInfo(logData) << QString("ED2入口（进入）已处理 - 车型代码:0x%1(%2), 车型名称:%3")
                                   .arg(modelCodeHexStr).arg(modelCodeStr).arg(modelInfo.name);
                } else {
                    qCWarning(logData) << QString("ED2入口 - 车型代码0x%1(%2)不在车型管理中，跳过")
                                      .arg(QString::number(ed2EntryModelCode, 16).toUpper())
                                      .arg(QString::number(ed2EntryModelCode, 10));
                }
            }
        } else if (ed2Status == 0x02) {
            // 状态2：处理取出
            if (ed2ExitModelCode > 0) {
                // 将车型代码转换为十进制字符串（例如：0x1234 -> "4660"）
                // 注意：车型管理界面保存的车型代码为10进制，所以需要转换为10进制去匹配
                QString modelCodeStr = QString::number(ed2ExitModelCode, 10);
                QString modelCodeHexStr = QString::number(ed2ExitModelCode, 16).toUpper();  // 用于日志显示
                if (m_modelManager->hasModel(modelCodeStr)) {
                    ModelManager::ModelInfo modelInfo = m_modelManager->getModelInfo(modelCodeStr);
                    
                    // 在取出之前，先从可视化界面获取位置数据，检查所有异常位置是否有addEmptyTray标志
                    // 注意：需要检查所有异常位置，而不仅仅是目标车型，因为removeDataAtExitWithModelMatch可能会先出掉其他异常车型
                    // 优先从可视化界面获取，因为可视化界面是最新的数据
                    QList<PositionData> ed2Positions = ui->ed2LineWidget->getPositionData();
                    for (const PositionData &pos : ed2Positions) {
                        if (pos.status == "异常" && pos.addEmptyTray && !pos.isEmpty) {
                            m_ed2ExitAddEmptyTrayMap[pos.modelType] = true;
                            qCInfo(logData) << QString("ED2位置%1的异常车型%2设置了addEmptyTray标志（从可视化界面获取）").arg(pos.position).arg(pos.modelType);
                        }
                    }
                    // 如果可视化界面没有，再从数据库加载作为备份
                    QList<PositionData> ed2DbPositions = m_database->loadPositionData("ED2");
                    for (const PositionData &pos : ed2DbPositions) {
                        if (pos.status == "异常" && pos.addEmptyTray && !pos.isEmpty) {
                            // 如果映射中还没有，才添加（可视化界面优先）
                            if (!m_ed2ExitAddEmptyTrayMap.contains(pos.modelType)) {
                                m_ed2ExitAddEmptyTrayMap[pos.modelType] = true;
                                qCInfo(logData) << QString("ED2位置%1的异常车型%2设置了addEmptyTray标志（从数据库获取）").arg(pos.position).arg(pos.modelType);
                            }
                        }
                    }
                    
                    // 从可视化界面移除（会自动发出dataExitedWithStatus信号，触发onED2DataExitedWithStatus创建记录）
                    bool removed = ui->ed2LineWidget->removeDataAtExitWithModelMatch(modelInfo.name);
                    
                    if (removed) {
                        // removeDataAtExitWithModelMatch会自动发出dataExitedWithStatus信号
                        // 该信号会触发onED2DataExitedWithStatus槽函数，自动创建记录和更新库区
                        // 所以这里不需要再手动创建记录和更新库区
                        qCInfo(logData) << QString("ED2出口（取出）已处理 - 车型代码:0x%1(%2), 车型名称:%3（由信号自动创建记录）")
                                       .arg(modelCodeHexStr).arg(modelCodeStr).arg(modelInfo.name);
                    } else {
                        // 匹配失败，检查是否有正常状态的车型（但不匹配）
                        // 从ED2可视化界面获取位置数据，查找第一个正常状态的车型
                        QList<PositionData> ed2Positions = ui->ed2LineWidget->getPositionData();
                        
                        QString actualModelName = "";
                        int quantity = 0;
                        
                        // 查找ED2中第一个正常状态的车型
                        for (const PositionData &pos : ed2Positions) {
                            if (!pos.isEmpty && pos.status == "正常") {
                                actualModelName = pos.modelType;
                                quantity = pos.quantity;
                                break;
                            }
                        }
                        
                        if (!actualModelName.isEmpty()) {
                            // 找到了正常状态的车型，但不匹配，创建记录，状态为"出口车型不匹配"
                            qCWarning(logData) << QString("ED2出口车型不匹配 - 指令车型:%1, 实际车型:%2")
                                               .arg(modelInfo.name).arg(actualModelName);
                            
                            // 创建记录
                            DataModel::TrayRecord mismatchRecord;
                            mismatchRecord.recordTime = recordTime;
                            mismatchRecord.lineName = "ED2生产线";
                            mismatchRecord.position = "出口";
                            mismatchRecord.trayType = "满托盘";
                            mismatchRecord.modelType = modelInfo.name;  // 使用指令车型
                            mismatchRecord.operation = "物品取出";
                            
                            // 设置状态为"出口车型不匹配"
                            QString statusKey = QString("%1|%2|%3")
                                              .arg(mismatchRecord.recordTime.toString("yyyy-MM-dd hh:mm:ss"))
                                              .arg(mismatchRecord.modelType)
                                              .arg(mismatchRecord.operation);
                            m_ed2RecordStatusMap[statusKey] = "出口车型不匹配";
                            m_ed2ExitStatus = "出口车型不匹配";
                            m_dataModel->addRecord(mismatchRecord);
                            
                            qCInfo(logData) << QString("已添加ED2出口车型不匹配记录 - 指令车型: %1, 实际车型: %2")
                                           .arg(modelInfo.name).arg(actualModelName);
                            
                            // 保存位置数据到数据库
                            savePositionDataToDatabase();
                        } else {
                            qCWarning(logData) << QString("ED2出口 - 未找到匹配的车型: %1").arg(modelInfo.name);
                        }
                    }
                } else {
                    qCWarning(logData) << QString("ED2出口 - 车型代码0x%1(%2)不在车型管理中，跳过")
                                      .arg(modelCodeHexStr).arg(modelCodeStr);
                }
            }
        }
    }  // 结束ED2状态处理（else块）
    
    // 3. 处理ED3状态（字节12，索引11）
    // 1=入口（进入），2=出口（取出），3=同时入口出口（优先处理取出，再处理进入）
    // 如果状态字节为0x00，则不处理ED3的车型代码
    // 状态去重：如果状态不为0且与上一次相同，则跳过；状态为0时重置标志
    if (ed3Status == 0x00) {
        // 如果当前状态为0，重置上一次状态为0，允许下次处理
        m_lastEd3Status = 0;
    } else if (ed3Status == m_lastEd3Status) {
        // 如果当前状态不为0，且与上一次状态相同，则跳过（避免重复处理）
        qCDebug(logData) << QString("ED3状态 - 状态0x%1与上一次相同，跳过处理（去重）")
                        .arg(ed3Status, 2, 16, QChar('0')).toUpper();
    } else {
        // 状态发生变化（从0变为非0，或从非0变为另一个非0值），更新上一次状态并处理
        m_lastEd3Status = ed3Status;
        // 如果状态是3（同时进入取出），优先处理取出，然后再处理进入
        // 因为进入会导致ED的托盘会往前移动
        if (ed3Status == 0x03) {
            // 先处理出口（取出）
            if (ed3ExitModelCode > 0) {
                // 将车型代码转换为十进制字符串（例如：0x1234 -> "4660"）
                // 注意：车型管理界面保存的车型代码为10进制，所以需要转换为10进制去匹配
                QString modelCodeStr = QString::number(ed3ExitModelCode, 10);
                QString modelCodeHexStr = QString::number(ed3ExitModelCode, 16).toUpper();  // 用于日志显示
                if (m_modelManager->hasModel(modelCodeStr)) {
                    ModelManager::ModelInfo modelInfo = m_modelManager->getModelInfo(modelCodeStr);
                    
                    // 在取出之前，先从可视化界面获取位置数据，检查所有异常位置是否有addEmptyTray标志
                    // 注意：需要检查所有异常位置，而不仅仅是目标车型，因为removeDataAtExitWithModelMatch可能会先出掉其他异常车型
                    // 优先从可视化界面获取，因为可视化界面是最新的数据
                    QList<PositionData> ed3Positions = ui->ed3LineWidget->getPositionData();
                    for (const PositionData &pos : ed3Positions) {
                        if (pos.status == "异常" && pos.addEmptyTray && !pos.isEmpty) {
                            m_ed3ExitAddEmptyTrayMap[pos.modelType] = true;
                            qCInfo(logData) << QString("ED3位置%1的异常车型%2设置了addEmptyTray标志（从可视化界面获取）").arg(pos.position).arg(pos.modelType);
                        }
                    }
                    // 如果可视化界面没有，再从数据库加载作为备份
                    QList<PositionData> ed3DbPositions = m_database->loadPositionData("ED3");
                    for (const PositionData &pos : ed3DbPositions) {
                        if (pos.status == "异常" && pos.addEmptyTray && !pos.isEmpty) {
                            // 如果映射中还没有，才添加（可视化界面优先）
                            if (!m_ed3ExitAddEmptyTrayMap.contains(pos.modelType)) {
                                m_ed3ExitAddEmptyTrayMap[pos.modelType] = true;
                                qCInfo(logData) << QString("ED3位置%1的异常车型%2设置了addEmptyTray标志（从数据库获取）").arg(pos.position).arg(pos.modelType);
                            }
                        }
                    }
                    
                    // 从可视化界面移除（会自动发出dataExitedWithStatus信号，触发onED3DataExitedWithStatus创建记录）
                    bool removed = ui->ed3LineWidget->removeDataAtExitWithModelMatch(modelInfo.name);
                    
                    if (removed) {
                        // removeDataAtExitWithModelMatch会自动发出dataExitedWithStatus信号
                        // 该信号会触发onED3DataExitedWithStatus槽函数，自动创建记录和更新库区
                        // 所以这里不需要再手动创建记录和更新库区
                        qCInfo(logData) << QString("ED3出口（取出）已处理 - 车型代码:0x%1(%2), 车型名称:%3（由信号自动创建记录）")
                                       .arg(modelCodeHexStr).arg(modelCodeStr).arg(modelInfo.name);
                    } else {
                        // 匹配失败，检查是否有正常状态的车型（但不匹配）
                        // 从ED3可视化界面获取位置数据，查找第一个正常状态的车型
                        QList<PositionData> ed3Positions = ui->ed3LineWidget->getPositionData();
                        
                        QString actualModelName = "";
                        int quantity = 0;
                        
                        // 查找ED3中第一个正常状态的车型
                        for (const PositionData &pos : ed3Positions) {
                            if (!pos.isEmpty && pos.status == "正常") {
                                actualModelName = pos.modelType;
                                quantity = pos.quantity;
                                break;
                            }
                        }
                        
                        if (!actualModelName.isEmpty()) {
                            // 找到了正常状态的车型，但不匹配，创建记录，状态为"出口车型不匹配"
                            qCWarning(logData) << QString("ED3出口车型不匹配 - 指令车型:%1, 实际车型:%2")
                                               .arg(modelInfo.name).arg(actualModelName);
                            
                            // 创建记录
                            DataModel::TrayRecord mismatchRecord;
                            mismatchRecord.recordTime = recordTime;
                            mismatchRecord.lineName = "ED3生产线";
                            mismatchRecord.position = "出口";
                            mismatchRecord.trayType = "满托盘";
                            mismatchRecord.modelType = modelInfo.name;  // 使用指令车型
                            mismatchRecord.operation = "物品取出";
                            
                            // 设置状态为"出口车型不匹配"
                            QString statusKey = QString("%1|%2|%3")
                                              .arg(mismatchRecord.recordTime.toString("yyyy-MM-dd hh:mm:ss"))
                                              .arg(mismatchRecord.modelType)
                                              .arg(mismatchRecord.operation);
                            m_ed3RecordStatusMap[statusKey] = "出口车型不匹配";
                            m_ed3ExitStatus = "出口车型不匹配";
                            m_dataModelED3->addRecord(mismatchRecord);
                            
                            qCInfo(logData) << QString("已添加ED3出口车型不匹配记录 - 指令车型: %1, 实际车型: %2")
                                           .arg(modelInfo.name).arg(actualModelName);
                            
                            // 保存位置数据到数据库
                            saveED3PositionDataToDatabase();
                        } else {
                            qCWarning(logData) << QString("ED3出口 - 未找到匹配的车型: %1").arg(modelInfo.name);
                        }
                    }
                } else {
                    qCWarning(logData) << QString("ED3出口 - 车型代码0x%1不在车型管理中，跳过")
                                      .arg(QString::number(ed3ExitModelCode, 16).toUpper());
                }
            }
            
            // 再处理入口（进入）
            if (ed3EntryModelCode > 0) {
                // 将车型代码转换为十进制字符串（例如：0x1234 -> "4660"）
                // 注意：车型管理界面保存的车型代码为10进制，所以需要转换为10进制去匹配
                QString modelCodeStr = QString::number(ed3EntryModelCode, 10);
                QString modelCodeHexStr = QString::number(ed3EntryModelCode, 16).toUpper();  // 用于日志显示
                if (m_modelManager->hasModel(modelCodeStr)) {
                    ModelManager::ModelInfo modelInfo = m_modelManager->getModelInfo(modelCodeStr);
                    
                    // 创建ED3记录
                    DataModel::TrayRecord record;
                    record.recordTime = recordTime;
                    record.lineName = "ED3生产线";
                    record.position = "入口";
                    record.trayType = "满托盘";
                    record.modelType = modelInfo.name;
                    record.operation = "投入";
                    
                    m_dataModelED3->addRecord(record);
                    
                    // 更新可视化界面（进入会导致托盘往前移动）
                    ui->ed3LineWidget->addDataAtEntry(modelInfo.name, modelInfo.quantity, modelInfo.color);
                    saveED3PositionDataToDatabase();
                    // 更新统计表格（入口时ED线数量增加）
                    updateED3StatisticsTable();
                    checkAndRemoveAbnormalExit("ED3");
                    
                    qCInfo(logData) << QString("ED3入口（进入）已处理 - 车型代码:0x%1(%2), 车型名称:%3")
                                   .arg(modelCodeHexStr).arg(modelCodeStr).arg(modelInfo.name);
                } else {
                    qCWarning(logData) << QString("ED3入口 - 车型代码0x%1(%2)不在车型管理中，跳过")
                                      .arg(QString::number(ed3EntryModelCode, 16).toUpper())
                                      .arg(QString::number(ed3EntryModelCode, 10));
                }
            }
        } else if (ed3Status == 0x01) {
            // 状态1：处理进入
            if (ed3EntryModelCode > 0) {
                // 将车型代码转换为十进制字符串（例如：0x1234 -> "4660"）
                // 注意：车型管理界面保存的车型代码为10进制，所以需要转换为10进制去匹配
                QString modelCodeStr = QString::number(ed3EntryModelCode, 10);
                QString modelCodeHexStr = QString::number(ed3EntryModelCode, 16).toUpper();  // 用于日志显示
                if (m_modelManager->hasModel(modelCodeStr)) {
                    ModelManager::ModelInfo modelInfo = m_modelManager->getModelInfo(modelCodeStr);
                    
                    // 创建ED3记录
                    DataModel::TrayRecord record;
                    record.recordTime = recordTime;
                    record.lineName = "ED3生产线";
                    record.position = "入口";
                    record.trayType = "满托盘";
                    record.modelType = modelInfo.name;
                    record.operation = "投入";
                    
                    m_dataModelED3->addRecord(record);
                    
                    // 更新可视化界面
                    ui->ed3LineWidget->addDataAtEntry(modelInfo.name, modelInfo.quantity, modelInfo.color);
                    // 更新库区管理：ED线+1
                    updateWarehouseOnEntry(modelInfo.name);
                    saveED3PositionDataToDatabase();
                    // 更新统计表格（入口时ED线数量增加）
                    updateED3StatisticsTable();
                    checkAndRemoveAbnormalExit("ED3");
                    
                    qCInfo(logData) << QString("ED3入口（进入）已处理 - 车型代码:0x%1(%2), 车型名称:%3")
                                   .arg(modelCodeHexStr).arg(modelCodeStr).arg(modelInfo.name);
                } else {
                    qCWarning(logData) << QString("ED3入口 - 车型代码0x%1(%2)不在车型管理中，跳过")
                                      .arg(QString::number(ed3EntryModelCode, 16).toUpper())
                                      .arg(QString::number(ed3EntryModelCode, 10));
                }
            }
        } else if (ed3Status == 0x02) {
            // 状态2：处理取出
            if (ed3ExitModelCode > 0) {
                // 将车型代码转换为十进制字符串（例如：0x1234 -> "4660"）
                // 注意：车型管理界面保存的车型代码为10进制，所以需要转换为10进制去匹配
                QString modelCodeStr = QString::number(ed3ExitModelCode, 10);
                QString modelCodeHexStr = QString::number(ed3ExitModelCode, 16).toUpper();  // 用于日志显示
                if (m_modelManager->hasModel(modelCodeStr)) {
                    ModelManager::ModelInfo modelInfo = m_modelManager->getModelInfo(modelCodeStr);
                    
                    // 在取出之前，先从可视化界面获取位置数据，检查所有异常位置是否有addEmptyTray标志
                    // 注意：需要检查所有异常位置，而不仅仅是目标车型，因为removeDataAtExitWithModelMatch可能会先出掉其他异常车型
                    // 优先从可视化界面获取，因为可视化界面是最新的数据
                    QList<PositionData> ed3Positions = ui->ed3LineWidget->getPositionData();
                    for (const PositionData &pos : ed3Positions) {
                        if (pos.status == "异常" && pos.addEmptyTray && !pos.isEmpty) {
                            m_ed3ExitAddEmptyTrayMap[pos.modelType] = true;
                            qCInfo(logData) << QString("ED3位置%1的异常车型%2设置了addEmptyTray标志（从可视化界面获取）").arg(pos.position).arg(pos.modelType);
                        }
                    }
                    // 如果可视化界面没有，再从数据库加载作为备份
                    QList<PositionData> ed3DbPositions = m_database->loadPositionData("ED3");
                    for (const PositionData &pos : ed3DbPositions) {
                        if (pos.status == "异常" && pos.addEmptyTray && !pos.isEmpty) {
                            // 如果映射中还没有，才添加（可视化界面优先）
                            if (!m_ed3ExitAddEmptyTrayMap.contains(pos.modelType)) {
                                m_ed3ExitAddEmptyTrayMap[pos.modelType] = true;
                                qCInfo(logData) << QString("ED3位置%1的异常车型%2设置了addEmptyTray标志（从数据库获取）").arg(pos.position).arg(pos.modelType);
                            }
                        }
                    }
                    
                    // 从可视化界面移除（会自动发出dataExitedWithStatus信号，触发onED3DataExitedWithStatus创建记录）
                    bool removed = ui->ed3LineWidget->removeDataAtExitWithModelMatch(modelInfo.name);
                    
                    if (removed) {
                        // removeDataAtExitWithModelMatch会自动发出dataExitedWithStatus信号
                        // 该信号会触发onED3DataExitedWithStatus槽函数，自动创建记录和更新库区
                        // 所以这里不需要再手动创建记录和更新库区
                        qCInfo(logData) << QString("ED3出口（取出）已处理 - 车型代码:0x%1(%2), 车型名称:%3（由信号自动创建记录）")
                                       .arg(modelCodeHexStr).arg(modelCodeStr).arg(modelInfo.name);
                    } else {
                        // 匹配失败，检查是否有正常状态的车型（但不匹配）
                        // 从ED3可视化界面获取位置数据，查找第一个正常状态的车型
                        QList<PositionData> ed3Positions = ui->ed3LineWidget->getPositionData();
                        
                        QString actualModelName = "";
                        int quantity = 0;
                        
                        // 查找ED3中第一个正常状态的车型
                        for (const PositionData &pos : ed3Positions) {
                            if (!pos.isEmpty && pos.status == "正常") {
                                actualModelName = pos.modelType;
                                quantity = pos.quantity;
                                break;
                            }
                        }
                        
                        if (!actualModelName.isEmpty()) {
                            // 找到了正常状态的车型，但不匹配，创建记录，状态为"出口车型不匹配"
                            qCWarning(logData) << QString("ED3出口车型不匹配 - 指令车型:%1, 实际车型:%2")
                                               .arg(modelInfo.name).arg(actualModelName);
                            
                            // 创建记录
                            DataModel::TrayRecord mismatchRecord;
                            mismatchRecord.recordTime = recordTime;
                            mismatchRecord.lineName = "ED3生产线";
                            mismatchRecord.position = "出口";
                            mismatchRecord.trayType = "满托盘";
                            mismatchRecord.modelType = modelInfo.name;  // 使用指令车型
                            mismatchRecord.operation = "物品取出";
                            
                            // 设置状态为"出口车型不匹配"
                            QString statusKey = QString("%1|%2|%3")
                                              .arg(mismatchRecord.recordTime.toString("yyyy-MM-dd hh:mm:ss"))
                                              .arg(mismatchRecord.modelType)
                                              .arg(mismatchRecord.operation);
                            m_ed3RecordStatusMap[statusKey] = "出口车型不匹配";
                            m_ed3ExitStatus = "出口车型不匹配";
                            m_dataModelED3->addRecord(mismatchRecord);
                            
                            qCInfo(logData) << QString("已添加ED3出口车型不匹配记录 - 指令车型: %1, 实际车型: %2")
                                           .arg(modelInfo.name).arg(actualModelName);
                            
                            // 保存位置数据到数据库
                            saveED3PositionDataToDatabase();
                        } else {
                            qCWarning(logData) << QString("ED3出口 - 未找到匹配的车型: %1").arg(modelInfo.name);
                        }
                    }
                } else {
                    qCWarning(logData) << QString("ED3出口 - 车型代码0x%1不在车型管理中，跳过")
                                      .arg(QString::number(ed3ExitModelCode, 16).toUpper());
                }
            }
        }
    }  // 结束ED3状态处理（else块）
    
    // 4. 处理总装记录（字节13，索引12）
    // 位标志：1=总装1（bit 0），2=总装2（bit 1），4=总装3（bit 2），8=backup（bit 3）
    // 重要规则：只有当状态字节的对应位为1时，才处理对应的车型代码
    
    // 先检查backup位（0x08）
    bool backupTriggered = (assemblyStatus & 0x08) != 0;  // backup状态位（bit 3）
    if (backupTriggered) {
        qCInfo(logData) << "检测到backup位触发（0x08）";
        
        // 检查backup复选框是否选中
        if (ui->checkBox_assembly_backup->isChecked()) {
            // 检查车型下拉框是否选择了车型
            int currentIndex = ui->comboBox_assembly_model->currentIndex();
            if (currentIndex > 0) {  // 大于0表示选择了车型（0是"请选择车型"）
                QString modelCode = ui->comboBox_assembly_model->currentData().toString();
                QString modelName = ui->comboBox_assembly_model->currentText();
                
                if (!modelCode.isEmpty() && !modelName.isEmpty()) {
                    qCInfo(logData) << QString("BACKUP操作触发 - 车型代码:%1, 车型名称:%2").arg(modelCode).arg(modelName);
                    
                    // 执行backup操作：实托盘-1，数量减少，空托盘+1
                    updateWarehouseOnBackup(modelName);
                    
                    // 操作完成后取消backup复选框选中状态
                    ui->checkBox_assembly_backup->setChecked(false);
                    qCInfo(logData) << "BACKUP操作完成，已取消backup复选框选中状态";
                } else {
                    qCWarning(logData) << "BACKUP触发但车型下拉框数据为空，跳过处理";
                }
            } else {
                qCWarning(logData) << "BACKUP触发但未选择车型，跳过处理";
            }
        } else {
            qCInfo(logData) << "BACKUP位触发但复选框未选中，跳过处理";
        }
    }
    
    // 处理正常的总装记录（排除backup位）
    unsigned char normalAssemblyStatus = assemblyStatus & 0x07;  // 只保留0x01, 0x02, 0x04位
    // 状态去重：如果状态不为0且与上一次相同，则跳过；状态为0时重置标志
    if (normalAssemblyStatus == 0x00) {
        // 如果当前状态为0，重置上一次状态为0，允许下次处理
        m_lastAssemblyStatus = 0;
    } else if (normalAssemblyStatus == m_lastAssemblyStatus) {
        // 如果当前状态不为0，且与上一次状态相同，则跳过（避免重复处理）
        qCDebug(logData) << QString("总装状态 - 状态0x%1与上一次相同，跳过处理（去重）")
                        .arg(normalAssemblyStatus, 2, 16, QChar('0')).toUpper();
    } else {
        // 状态发生变化（从0变为非0，或从非0变为另一个非0值），更新上一次状态并处理
        m_lastAssemblyStatus = normalAssemblyStatus;
        qCInfo(logData) << QString("总装状态字节: 0x%1 (排除backup位)").arg(normalAssemblyStatus, 2, 16, QChar('0')).toUpper();
        
        // 解析位标志
        bool assembly1 = (normalAssemblyStatus & 0x01) != 0;  // 总装1状态位（bit 0）
        bool assembly2 = (normalAssemblyStatus & 0x02) != 0;  // 总装2状态位（bit 1）
        bool assembly3 = (normalAssemblyStatus & 0x04) != 0;  // 总装3状态位（bit 2）
        
        qCInfo(logData) << QString("总装位标志 - 总装1:%1, 总装2:%2, 总装3:%3")
                       .arg(assembly1 ? "触发" : "未触发")
                       .arg(assembly2 ? "触发" : "未触发")
                       .arg(assembly3 ? "触发" : "未触发");
        
        // 处理总装1（只有状态位为1且车型代码大于0时才处理）
        if (assembly1) {
            if (assembly1ModelCode > 0) {
                // 将车型代码转换为十进制字符串（例如：0x1234 -> "4660"）
                // 注意：车型管理界面保存的车型代码为10进制，所以需要转换为10进制去匹配
                QString modelCodeStr = QString::number(assembly1ModelCode, 10);
                QString modelCodeHexStr = QString::number(assembly1ModelCode, 16).toUpper();  // 用于日志显示
                QString modelName = "未知车型";
                
                if (m_modelManager->hasModel(modelCodeStr)) {
                    ModelManager::ModelInfo modelInfo = m_modelManager->getModelInfo(modelCodeStr);
                    modelName = modelInfo.name;
                } else {
                    modelName = QString("车型0x%1").arg(modelCodeHexStr);
                }
                
                qCInfo(logData) << QString("总装1触发 - 车型代码:0x%1(%2), 车型名称:%3").arg(modelCodeHexStr).arg(modelCodeStr).arg(modelName);
                
                AssemblyRecord record;
                record.modelCode = modelCodeStr;
                record.modelName = modelName;
                record.recordDateTime = recordTime;
                
                saveAssemblyRecordToDatabase(record);
                addAssemblyRecordToTable(record);
                
                // 更新库区数据：总装时，实托盘-1，空托盘+1，数量减去车型绑定的数量
                updateWarehouseOnAssembly(modelName);
                
                // 发送总装记录到客户端
                sendAssemblyRecordToClients(modelName);
            } else {
                qCWarning(logData) << "总装1状态位为1，但车型代码为0，跳过处理";
            }
        }
        
        // 处理总装2（只有状态位为1且车型代码大于0时才处理）
        if (assembly2) {
            if (assembly2ModelCode > 0) {
                // 将车型代码转换为十进制字符串（例如：0x1234 -> "4660"）
                // 注意：车型管理界面保存的车型代码为10进制，所以需要转换为10进制去匹配
                QString modelCodeStr = QString::number(assembly2ModelCode, 10);
                QString modelCodeHexStr = QString::number(assembly2ModelCode, 16).toUpper();  // 用于日志显示
                QString modelName = "未知车型";
                
                if (m_modelManager->hasModel(modelCodeStr)) {
                    ModelManager::ModelInfo modelInfo = m_modelManager->getModelInfo(modelCodeStr);
                    modelName = modelInfo.name;
                } else {
                    modelName = QString("车型0x%1").arg(modelCodeHexStr);
                }
                
                qCInfo(logData) << QString("总装2触发 - 车型代码:0x%1(%2), 车型名称:%3").arg(modelCodeHexStr).arg(modelCodeStr).arg(modelName);
                
                AssemblyRecord record;
                record.modelCode = modelCodeStr;
                record.modelName = modelName;
                record.recordDateTime = recordTime;
                
                saveAssemblyRecordToDatabase(record);
                addAssemblyRecordToTable(record);
                
                // 更新库区数据：总装时，实托盘-1，空托盘+1，数量减去车型绑定的数量
                updateWarehouseOnAssembly(modelName);
                
                // 发送总装记录到客户端
                sendAssemblyRecordToClients(modelName);
            } else {
                qCWarning(logData) << "总装2状态位为1，但车型代码为0，跳过处理";
            }
        }
        
        // 处理总装3（只有状态位为1且车型代码大于0时才处理）
        if (assembly3) {
            if (assembly3ModelCode > 0) {
                // 将车型代码转换为十进制字符串（例如：0x1234 -> "4660"）
                // 注意：车型管理界面保存的车型代码为10进制，所以需要转换为10进制去匹配
                QString modelCodeStr = QString::number(assembly3ModelCode, 10);
                QString modelCodeHexStr = QString::number(assembly3ModelCode, 16).toUpper();  // 用于日志显示
                QString modelName = "未知车型";
                
                if (m_modelManager->hasModel(modelCodeStr)) {
                    ModelManager::ModelInfo modelInfo = m_modelManager->getModelInfo(modelCodeStr);
                    modelName = modelInfo.name;
                } else {
                    modelName = QString("车型0x%1").arg(modelCodeHexStr);
                }
                
                qCInfo(logData) << QString("总装3触发 - 车型代码:0x%1(%2), 车型名称:%3").arg(modelCodeHexStr).arg(modelCodeStr).arg(modelName);
                
                AssemblyRecord record;
                record.modelCode = modelCodeStr;
                record.modelName = modelName;
                record.recordDateTime = recordTime;
                
                saveAssemblyRecordToDatabase(record);
                addAssemblyRecordToTable(record);
                
                // 更新库区数据：总装时，实托盘-1，空托盘+1，数量减去车型绑定的数量
                updateWarehouseOnAssembly(modelName);
                
                // 发送总装记录到客户端
                sendAssemblyRecordToClients(modelName);
            } else {
                qCWarning(logData) << "总装3状态位为1，但车型代码为0，跳过处理";
            }
        }
    }  // 结束总装状态处理（else块）
}

void MainWindow::updateAssemblyPickupTable()
{
    qCInfo(logData) << "更新总装引取表格（使用保存的班次时间设置）";
    
    // 清空表格
    ui->tableWidget_assembly_pickup->setRowCount(0);
    
    // 获取当前班次的时间范围（使用保存的班次时间设置）
    QDateTime startTime, endTime;
    getCurrentShiftTimeRange(startTime, endTime);
    
    qCInfo(logData) << QString("时间范围: %1 到 %2")
                    .arg(startTime.toString("yyyy-MM-dd HH:mm:ss"))
                    .arg(endTime.toString("yyyy-MM-dd HH:mm:ss"));
    
    // 从总装记录表格中统计每个车型的引取数量和空实交换次数
    QMap<QString, int> exchangeCountMap;  // 车型名称 -> 空实交换次数
    
    QTableWidget *assemblyTable = ui->tableWidget_assembly;
    int modelNameColumn = 1;  // 车型名称列索引
    int dateColumn = 2;  // 日期列索引
    
    // 遍历总装记录表格，统计每个车型的数据
    for (int row = 0; row < assemblyTable->rowCount(); ++row) {
        // 如果行被隐藏（筛选），跳过
        if (assemblyTable->isRowHidden(row)) {
            continue;
        }
        
        QTableWidgetItem *modelNameItem = assemblyTable->item(row, modelNameColumn);
        QTableWidgetItem *dateItem = assemblyTable->item(row, dateColumn);
        if (!modelNameItem || !dateItem) {
            continue;
        }
        
        QString modelName = modelNameItem->text();
        if (modelName.isEmpty()) {
            continue;
        }
        
        // 解析日期时间字符串
        QString dateTimeStr = dateItem->text();
        QDateTime recordDateTime = QDateTime::fromString(dateTimeStr, "yyyy-MM-dd hh:mm:ss");
        if (!recordDateTime.isValid()) {
            // 尝试24小时制格式
            recordDateTime = QDateTime::fromString(dateTimeStr, "yyyy-MM-dd HH:mm:ss");
        }
        if (!recordDateTime.isValid()) {
            // 尝试只包含日期的格式
            recordDateTime = QDateTime::fromString(dateTimeStr, "yyyy-MM-dd");
        }
        
        // 检查时间是否在范围内
        if (!recordDateTime.isValid()) {
            continue;
        }
        
        // 检查时间是否在范围内（处理跨天的情况）
        bool inRange = false;
        if (startTime <= endTime) {
            // 不跨天的情况
            inRange = (recordDateTime >= startTime && recordDateTime <= endTime);
        } else {
            // 跨天的情况（例如夜班从昨天17:31到今天7:14）
            // 如果记录时间在今天endTime之前，且大于等于昨天startTime，则在范围内
            QDateTime now = QDateTime::currentDateTime();
            if (recordDateTime.date() == now.date()) {
                // 记录时间是今天
                inRange = (recordDateTime <= endTime);
            } else if (recordDateTime.date() == now.date().addDays(-1)) {
                // 记录时间是昨天
                inRange = (recordDateTime >= startTime);
            }
        }
        
        if (!inRange) {
            continue;
        }
        
        // 每次总装记录代表一次空实交换
        exchangeCountMap[modelName]++;
    }
    
    // 获取所有车型的绑定数量
    QList<ModelManager::ModelInfo> models = m_modelManager->getAllModels();
    QMap<QString, int> modelQuantityMap;  // 车型名称 -> 绑定数量
    for (const auto &model : models) {
        modelQuantityMap[model.name] = model.quantity;
    }
    
    // 显示所有车型，即使数量为0也要显示
    for (const auto &model : models) {
        QString modelName = model.name;
        int exchangeCount = exchangeCountMap.value(modelName, 0);  // 如果没有记录，则为0
        
        // 引取数量 = 空实交换次数 × 绑定数量
        int quantityPerTray = modelQuantityMap.value(modelName, 0);
        int pickupCount = exchangeCount * quantityPerTray;
        
        int row = ui->tableWidget_assembly_pickup->rowCount();
        ui->tableWidget_assembly_pickup->insertRow(row);
        
        // 车型名称
        ui->tableWidget_assembly_pickup->setItem(row, 0, new QTableWidgetItem(modelName));
        
        // 引取数量/台
        ui->tableWidget_assembly_pickup->setItem(row, 1, new QTableWidgetItem(QString::number(pickupCount)));
        
        // 空实交换次数
        ui->tableWidget_assembly_pickup->setItem(row, 2, new QTableWidgetItem(QString::number(exchangeCount)));
    }
    
    qCInfo(logData) << QString("总装引取表格已更新，共%1个车型").arg(models.size());
}

void MainWindow::onPickupShiftToggleClicked(bool checked)
{
    // 手动切换时，关闭自动模式
    m_pickupShiftAutoMode = false;
    
    // checked=true表示白班，checked=false表示夜班
    m_pickupIsDayShift = checked;
    
    // 更新按钮文本
    if (checked) {
        ui->pushButton_pickup_shift_toggle->setText("白班");
    } else {
        ui->pushButton_pickup_shift_toggle->setText("夜班");
    }
    
    qCInfo(logData) << QString("手动切换班次: %1").arg(checked ? "白班" : "夜班");
    
    // 更新引取表格
    updateAssemblyPickupTable();
    
    // 更新ED2统计表格
    updateED2StatisticsTable();
    
    // 更新ED3统计表格
    updateED3StatisticsTable();
}

void MainWindow::autoUpdatePickupShift()
{
    // 根据当前时间判断是白班还是夜班
    QDateTime now = QDateTime::currentDateTime();
    QTime currentTime = now.time();
    
    // 白班：7:15到17:30
    // 夜班：17:31到第二天7:14
    bool shouldBeDayShift = false;
    
    if (currentTime >= QTime(7, 15, 0) && currentTime <= QTime(17, 30, 0)) {
        // 在白班时间范围内
        shouldBeDayShift = true;
    } else {
        // 在夜班时间范围内（17:31-23:59 或 00:00-7:14）
        shouldBeDayShift = false;
    }
    
    if (m_pickupShiftAutoMode) {
        // 自动模式：如果班次需要切换，则切换
        if (m_pickupIsDayShift != shouldBeDayShift) {
            m_pickupIsDayShift = shouldBeDayShift;
            
            // 更新按钮状态和文本
            ui->pushButton_pickup_shift_toggle->blockSignals(true);  // 阻止信号触发手动模式
            ui->pushButton_pickup_shift_toggle->setChecked(shouldBeDayShift);
            ui->pushButton_pickup_shift_toggle->setText(shouldBeDayShift ? "白班" : "夜班");
            ui->pushButton_pickup_shift_toggle->blockSignals(false);
            
            qCInfo(logData) << QString("自动切换班次: %1").arg(shouldBeDayShift ? "白班" : "夜班");
            
            // 更新引取表格
            updateAssemblyPickupTable();
        }
        
        // 无论班次是否切换，都更新ED2和ED3统计表格（因为时间范围可能变化）
        updateED2StatisticsTable();
        updateED3StatisticsTable();
        
        // 更新AGT滑槽记录表格（只显示当前班次的记录）
        loadAgtSlotRecordsFromDatabase();
        
        // 更新电泳数据记录表格（只显示当前班次的记录）
        refreshTrayRecordsForCurrentShift();
    } else {
        // 手动模式：检查手动选择的班次是否与当前时间应该的班次一致
        if (m_pickupIsDayShift == shouldBeDayShift) {
            // 一致，自动恢复自动模式
            m_pickupShiftAutoMode = true;
            qCInfo(logData) << QString("手动选择的班次与当前时间一致，自动恢复自动模式 - %1").arg(shouldBeDayShift ? "白班" : "夜班");
        }
        
        // 手动模式也更新ED2和ED3统计表格（使用当前选择的班次）
        updateED2StatisticsTable();
        updateED3StatisticsTable();
        
        // 更新电泳数据记录表格（只显示当前班次的记录）
        refreshTrayRecordsForCurrentShift();
    }
}

// ==================== 定时上报相关方法 ====================

void MainWindow::startPeriodicReport()
{
    if (m_reportTimer->isActive()) {
        qCInfo(logData) << "定时上报已在运行";
        return;
    }
    
    m_reportStep = 0;  // 重置步骤
    m_reportTimer->start();
    qCInfo(logData) << "定时上报已启动，每1秒发送一个部分，5秒完成一轮";
}

void MainWindow::stopPeriodicReport()
{
    if (m_reportTimer->isActive()) {
        m_reportTimer->stop();
        qCInfo(logData) << "定时上报已停止";
    }
}

void MainWindow::onReportTimerTimeout()
{
    switch (m_reportStep) {
        case 0:
            sendSlotInfoToServer();
            break;
        case 1:
            sendWarehouseInfoToServer();
            break;
        case 2:
            // 第3秒：等待，给时间组织数据
            qCDebug(logData) << "组织车型统计数据中...";
            break;
        case 3:
            // 第4秒：等待，给时间组织数据
            qCDebug(logData) << "组织车型统计数据中...";
            break;
        case 4:
            // 第5秒：发送完整的车型统计信息
            sendModelStatisticsToServer();
            break;
    }
    
    // 循环步骤：0 -> 1 -> 2 -> 3 -> 4 -> 0
    m_reportStep = (m_reportStep + 1) % 5;
}

void MainWindow::sendSlotInfoToServer()
{
    if (!m_serverTcpConnected) {
        qCDebug(logData) << "服务端未连接，跳过发送槽位信息";
        return;
    }
    
    QJsonObject rootObj;
    rootObj["action"] = "show";
    rootObj["type"] = "ED Slot Information";
    rootObj["timestamp"] = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
    
    QJsonObject dataObj;
    
    // ED2槽位信息
    QJsonArray ed2SlotsArray;
    QList<PositionData> ed2Positions = ui->ed2LineWidget->getPositionData();
    for (int i = 0; i < 44; i++) {
        QJsonObject slotObj;
        slotObj["position"] = i;
        if (i < ed2Positions.size() && !ed2Positions[i].isEmpty) {
            slotObj["modelType"] = ed2Positions[i].modelType;
            slotObj["status"] = ed2Positions[i].status;
        } else {
            slotObj["modelType"] = "";
            slotObj["status"] = "";
        }
        ed2SlotsArray.append(slotObj);
    }
    dataObj["ed2Slots"] = ed2SlotsArray;
    
    // ED3槽位信息
    QJsonArray ed3SlotsArray;
    QList<PositionData> ed3Positions = ui->ed3LineWidget->getPositionData();
    for (int i = 0; i < 44; i++) {
        QJsonObject slotObj;
        slotObj["position"] = i;
        if (i < ed3Positions.size() && !ed3Positions[i].isEmpty) {
            slotObj["modelType"] = ed3Positions[i].modelType;
            slotObj["status"] = ed3Positions[i].status;
        } else {
            slotObj["modelType"] = "";
            slotObj["status"] = "";
        }
        ed3SlotsArray.append(slotObj);
    }
    dataObj["ed3Slots"] = ed3SlotsArray;
    
    rootObj["data"] = dataObj;
    
    QJsonDocument jsonDoc(rootObj);
    QString jsonData = jsonDoc.toJson(QJsonDocument::Compact);
    
    m_serverTcpWorkerThread->sendString(jsonData);
}

void MainWindow::sendStatisticsToServer()
{
    if (!m_serverTcpConnected) {
        qCDebug(logData) << "服务端未连接，跳过发送统计信息";
        return;
    }
    
    // 确保统计表格已更新
    updateED2StatisticsTable();
    updateED3StatisticsTable();
    
    QJsonObject rootObj;
    rootObj["action"] = "show";
    rootObj["type"] = "ED Statistical Information";
    rootObj["timestamp"] = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
    
    QJsonObject dataObj;
    
    // ED2统计信息
    QJsonArray ed2StatisticsArray;
    QTableWidget *ed2Table = ui->tableWidget;
    for (int row = 0; row < ed2Table->rowCount(); row++) {
        // 第一组：第0列是车型名称，第1列是搬出统计，第2列是ED线数量
        QTableWidgetItem *nameItem1 = ed2Table->item(row, 0);
        QTableWidgetItem *trayItem1 = ed2Table->item(row, 1);
        QTableWidgetItem *edLineItem1 = ed2Table->item(row, 2);
        if (nameItem1 && trayItem1 && edLineItem1) {
            QString modelName = nameItem1->text().trimmed();
            if (!modelName.isEmpty()) {
                QJsonObject statObj;
                statObj["modelName"] = modelName;
                statObj["trayCount"] = edLineItem1->text().toInt();  // 改为上报ED线数量
                statObj["edLineCount"] = edLineItem1->text().toInt();
                ed2StatisticsArray.append(statObj);
            }
        }
        
        // 第二组：第3列是车型名称，第4列是搬出统计，第5列是ED线数量
        QTableWidgetItem *nameItem2 = ed2Table->item(row, 3);
        QTableWidgetItem *trayItem2 = ed2Table->item(row, 4);
        QTableWidgetItem *edLineItem2 = ed2Table->item(row, 5);
        if (nameItem2 && trayItem2 && edLineItem2) {
            QString modelName = nameItem2->text().trimmed();
            if (!modelName.isEmpty()) {
                QJsonObject statObj;
                statObj["modelName"] = modelName;
                statObj["trayCount"] = edLineItem2->text().toInt();  // 改为上报ED线数量
                statObj["edLineCount"] = edLineItem2->text().toInt();
                ed2StatisticsArray.append(statObj);
            }
        }
        
        // 第三组：第6列是车型名称，第7列是搬出统计，第8列是ED线数量
        QTableWidgetItem *nameItem3 = ed2Table->item(row, 6);
        QTableWidgetItem *trayItem3 = ed2Table->item(row, 7);
        QTableWidgetItem *edLineItem3 = ed2Table->item(row, 8);
        if (nameItem3 && trayItem3 && edLineItem3) {
            QString modelName = nameItem3->text().trimmed();
            if (!modelName.isEmpty()) {
                QJsonObject statObj;
                statObj["modelName"] = modelName;
                statObj["trayCount"] = edLineItem3->text().toInt();  // 改为上报ED线数量
                statObj["edLineCount"] = edLineItem3->text().toInt();
                ed2StatisticsArray.append(statObj);
            }
        }
    }
    dataObj["ed2Statistics"] = ed2StatisticsArray;
    
    // ED3统计信息
    QJsonArray ed3StatisticsArray;
    QTableWidget *ed3Table = ui->tableWidget_2;
    for (int row = 0; row < ed3Table->rowCount(); row++) {
        // 第一组：第0列是车型名称，第1列是搬出统计，第2列是ED线数量
        QTableWidgetItem *nameItem1 = ed3Table->item(row, 0);
        QTableWidgetItem *trayItem1 = ed3Table->item(row, 1);
        QTableWidgetItem *edLineItem1 = ed3Table->item(row, 2);
        if (nameItem1 && trayItem1 && edLineItem1) {
            QString modelName = nameItem1->text().trimmed();
            if (!modelName.isEmpty()) {
                QJsonObject statObj;
                statObj["modelName"] = modelName;
                statObj["trayCount"] = edLineItem1->text().toInt();  // 改为上报ED线数量
                statObj["edLineCount"] = edLineItem1->text().toInt();
                ed3StatisticsArray.append(statObj);
            }
        }
        
        // 第二组：第3列是车型名称，第4列是搬出统计，第5列是ED线数量
        QTableWidgetItem *nameItem2 = ed3Table->item(row, 3);
        QTableWidgetItem *trayItem2 = ed3Table->item(row, 4);
        QTableWidgetItem *edLineItem2 = ed3Table->item(row, 5);
        if (nameItem2 && trayItem2 && edLineItem2) {
            QString modelName = nameItem2->text().trimmed();
            if (!modelName.isEmpty()) {
                QJsonObject statObj;
                statObj["modelName"] = modelName;
                statObj["trayCount"] = edLineItem2->text().toInt();  // 改为上报ED线数量
                statObj["edLineCount"] = edLineItem2->text().toInt();
                ed3StatisticsArray.append(statObj);
            }
        }
        
        // 第三组：第6列是车型名称，第7列是搬出统计，第8列是ED线数量
        QTableWidgetItem *nameItem3 = ed3Table->item(row, 6);
        QTableWidgetItem *trayItem3 = ed3Table->item(row, 7);
        QTableWidgetItem *edLineItem3 = ed3Table->item(row, 8);
        if (nameItem3 && trayItem3 && edLineItem3) {
            QString modelName = nameItem3->text().trimmed();
            if (!modelName.isEmpty()) {
                QJsonObject statObj;
                statObj["modelName"] = modelName;
                statObj["trayCount"] = edLineItem3->text().toInt();  // 改为上报ED线数量
                statObj["edLineCount"] = edLineItem3->text().toInt();
                ed3StatisticsArray.append(statObj);
            }
        }
    }
    dataObj["ed3Statistics"] = ed3StatisticsArray;
    
    rootObj["data"] = dataObj;
    
    QJsonDocument jsonDoc(rootObj);
    QString jsonData = jsonDoc.toJson(QJsonDocument::Compact);
    
    m_serverTcpWorkerThread->sendString(jsonData);
}

void MainWindow::sendWarehouseInfoToServer()
{
    if (!m_serverTcpConnected) {
        qCDebug(logData) << "服务端未连接，跳过发送库区管理信息";
        return;
    }
    
    // 从数据库加载库区数据
    QList<WarehouseArea> warehouses = m_database->loadWarehouseAreas();
    
    QJsonObject rootObj;
    rootObj["action"] = "show";
    rootObj["type"] = "Storage Area Management Information";
    rootObj["timestamp"] = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
    
    QJsonObject dataObj;
    QJsonArray warehousesArray;
    
    for (const WarehouseArea &warehouse : warehouses) {
        QJsonObject warehouseObj;
        warehouseObj["modelCode"] = warehouse.modelCode;
        warehouseObj["modelName"] = warehouse.modelName;
        warehouseObj["maxStockPerUnit"] = warehouse.maxStockPerUnit;
        warehouseObj["standardStockPerUnit"] = warehouse.standardStockPerUnit;
        warehouseObj["minStockPerUnit"] = warehouse.minStockPerUnit;
        warehouseObj["alertStockPerUnit"] = warehouse.alertStockPerUnit;
        warehouseObj["quantity"] = warehouse.quantity;
        warehouseObj["edLineCount"] = warehouse.edLineCount;
        warehouseObj["fullTrayCount"] = warehouse.fullTrayCount;
        warehouseObj["totalCount"] = warehouse.edLineCount + warehouse.fullTrayCount;  // 合计 = ED线 + 实托盘
        warehouseObj["emptyTrayCount"] = warehouse.emptyTrayCount;
        warehouseObj["backupStockPerUnit"] = warehouse.backupStockPerUnit;
        
        // 计算合计列的状态
        // 0: 正常, 1: 超出最大在库, 2: 少于最小在库或警戒在库
        int totalCount = warehouse.edLineCount + warehouse.fullTrayCount;
        int status = 0;  // 默认为正常
        
        // 优先级：超过最大在库 > 少于最小在库或少于警戒在库 > 正常范围
        if (warehouse.maxStockPerUnit > 0 && totalCount > warehouse.maxStockPerUnit) {
            // 超出最大在库
            status = 1;
        } else if ((warehouse.minStockPerUnit > 0 && totalCount < warehouse.minStockPerUnit) ||
                   (warehouse.alertStockPerUnit > 0 && totalCount < warehouse.alertStockPerUnit)) {
            // 少于最小在库或警戒在库
            status = 2;
        }
        
        warehouseObj["status"] = status;
        warehousesArray.append(warehouseObj);
    }
    
    dataObj["warehouses"] = warehousesArray;
    rootObj["data"] = dataObj;
    
    QJsonDocument jsonDoc(rootObj);
    QString jsonData = jsonDoc.toJson(QJsonDocument::Compact);
    
    m_serverTcpWorkerThread->sendString(jsonData);
}

void MainWindow::sendAssemblyPickupToServer()
{
    if (!m_serverTcpConnected) {
        qCDebug(logData) << "服务端未连接，跳过发送总装引取信息";
        return;
    }
    
    // 确保总装引取表格已更新
    updateAssemblyPickupTable();
    
    QJsonObject rootObj;
    rootObj["action"] = "show";
    rootObj["type"] = "Final Assembly Withdrawal Information";
    rootObj["timestamp"] = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
    
    QJsonObject dataObj;
    
    // 获取当前班次（使用保存的班次时间设置）
    QDateTime startTime, endTime;
    getCurrentShiftTimeRange(startTime, endTime);
    
    // 判断是早班还是晚班（用于日志显示）
    bool isDayShift = false;
    QString dayShiftStartStr = m_database->loadSystemConfig("day_shift_start", "07:15");
    QString dayShiftEndStr = m_database->loadSystemConfig("day_shift_end", "17:30");
    QTime dayShiftStart = QTime::fromString(dayShiftStartStr, "HH:mm");
    QTime dayShiftEnd = QTime::fromString(dayShiftEndStr, "HH:mm");
    if (!dayShiftStart.isValid()) dayShiftStart = QTime(7, 15);
    if (!dayShiftEnd.isValid()) dayShiftEnd = QTime(17, 30);
    
    QDateTime now = QDateTime::currentDateTime();
    QTime currentTime = now.time();
    if (dayShiftEnd >= dayShiftStart) {
        // 早班不跨天
        isDayShift = (currentTime >= dayShiftStart && currentTime < dayShiftEnd);
    } else {
        // 早班跨天（理论上不应该，但处理一下）
        isDayShift = !(currentTime >= dayShiftEnd && currentTime < dayShiftStart);
    }
    
    QString shift = isDayShift ? "白班" : "夜班";
    dataObj["shift"] = shift;
    
    // 从总装引取表格获取数据
    QJsonArray pickupDataArray;
    QTableWidget *pickupTable = ui->tableWidget_assembly_pickup;
    for (int row = 0; row < pickupTable->rowCount(); row++) {
        QTableWidgetItem *nameItem = pickupTable->item(row, 0);  // 车型名称列
        QTableWidgetItem *pickupItem = pickupTable->item(row, 1);  // 引取数量/台列
        QTableWidgetItem *exchangeItem = pickupTable->item(row, 2);  // 空实交换次数列
        
        if (nameItem && pickupItem && exchangeItem) {
            QJsonObject pickupObj;
            pickupObj["modelName"] = nameItem->text();
            pickupObj["pickupCount"] = pickupItem->text().toInt();
            pickupObj["exchangeCount"] = exchangeItem->text().toInt();
            pickupDataArray.append(pickupObj);
        }
    }
    
    dataObj["pickupData"] = pickupDataArray;
    rootObj["data"] = dataObj;
    
    QJsonDocument jsonDoc(rootObj);
    QString jsonData = jsonDoc.toJson(QJsonDocument::Compact);
    
    m_serverTcpWorkerThread->sendString(jsonData);
}

void MainWindow::sendModelStatisticsToServer()
{
    if (!m_serverTcpConnected) {
        qCDebug(logData) << "服务端未连接，跳过发送车型统计信息";
        return;
    }
    
    // 获取当前班次时间范围
    QDateTime startTime, endTime;
    getCurrentShiftTimeRange(startTime, endTime);
    
    // 获取所有车型
    QList<ModelManager::ModelInfo> allModels = m_modelManager->getAllModels();
    if (allModels.isEmpty()) {
        qCDebug(logData) << "没有车型数据，跳过发送车型统计信息";
        return;
    }
    
    // 加载当前班次的数据
    QList<AgtSlotRecord> agtRecords = m_database->loadAgtSlotRecordsByTimeRange(startTime, endTime);
    QList<TrayRecord> ed2Records = m_database->loadTrayRecordsByTimeRange(startTime, endTime, "ED2");
    QList<TrayRecord> ed3Records = m_database->loadTrayRecordsByTimeRange(startTime, endTime, "ED3");
    QList<WarehouseArea> warehouses = m_database->loadWarehouseAreas();
    
    // 确保总装引取表格已更新
    updateAssemblyPickupTable();
    
    // 统计AGT滑槽数据（按车型代码）
    QMap<QString, int> agtFullOutCount;  // 车型代码 -> 实托盘搬出次数
    QMap<QString, int> agtEmptyInCount;  // 车型代码 -> 空托盘搬入次数
    for (const AgtSlotRecord &record : agtRecords) {
        if (record.status == "实托盘搬出") {
            agtFullOutCount[record.modelCode]++;
        } else if (record.status == "空托盘搬入") {
            agtEmptyInCount[record.modelCode]++;
        }
    }
    
    // ED2 的“送入”和 ED3 的“投入”都保存为“进入”状态，异常取出单独记录。
    // 统计ED2数据（按车型名称）
    QMap<QString, int> ed2EntryCount;  // 车型名称 -> 进入次数
    QMap<QString, int> ed2ExitCount;   // 车型名称 -> 取出次数
    for (const TrayRecord &record : ed2Records) {
        if (record.status == "进入") {
            ed2EntryCount[record.modelType]++;
        } else if (record.status == "取出") {
            ed2ExitCount[record.modelType]++;
        }
    }
    
    // 统计ED3数据（按车型名称）
    QMap<QString, int> ed3EntryCount;  // 车型名称 -> 进入次数
    QMap<QString, int> ed3ExitCount;   // 车型名称 -> 取出次数
    for (const TrayRecord &record : ed3Records) {
        if (record.status == "进入") {
            ed3EntryCount[record.modelType]++;
        } else if (record.status == "取出") {
            ed3ExitCount[record.modelType]++;
        }
    }
    
    // 确保统计表格已更新
    updateED2StatisticsTable();
    updateED3StatisticsTable();
    
    // 从统计表格读取ED2和ED3的ED线数量
    QMap<QString, int> ed2LineCount;  // 车型名称 -> ED2线数量
    QMap<QString, int> ed3LineCount;  // 车型名称 -> ED3线数量
    
    // 从ED2统计表格读取（tableWidget，每行3组，每组3列：车型名称、搬出统计、ED线数量）
    QTableWidget *ed2Table = ui->tableWidget;
    for (int row = 0; row < ed2Table->rowCount(); row++) {
        // 第一组：第0列是车型名称，第2列是ED线数量
        QTableWidgetItem *nameItem1 = ed2Table->item(row, 0);
        QTableWidgetItem *edLineItem1 = ed2Table->item(row, 2);
        if (nameItem1 && edLineItem1) {
            QString modelName = nameItem1->text().trimmed();
            if (!modelName.isEmpty()) {
                ed2LineCount[modelName] = edLineItem1->text().toInt();
            }
        }
        
        // 第二组：第3列是车型名称，第5列是ED线数量
        QTableWidgetItem *nameItem2 = ed2Table->item(row, 3);
        QTableWidgetItem *edLineItem2 = ed2Table->item(row, 5);
        if (nameItem2 && edLineItem2) {
            QString modelName = nameItem2->text().trimmed();
            if (!modelName.isEmpty()) {
                ed2LineCount[modelName] = edLineItem2->text().toInt();
            }
        }
        
        // 第三组：第6列是车型名称，第8列是ED线数量
        QTableWidgetItem *nameItem3 = ed2Table->item(row, 6);
        QTableWidgetItem *edLineItem3 = ed2Table->item(row, 8);
        if (nameItem3 && edLineItem3) {
            QString modelName = nameItem3->text().trimmed();
            if (!modelName.isEmpty()) {
                ed2LineCount[modelName] = edLineItem3->text().toInt();
            }
        }
    }
    
    // 从ED3统计表格读取（tableWidget_2，每行3组，每组3列：车型名称、搬出统计、ED线数量）
    QTableWidget *ed3Table = ui->tableWidget_2;
    for (int row = 0; row < ed3Table->rowCount(); row++) {
        // 第一组：第0列是车型名称，第2列是ED线数量
        QTableWidgetItem *nameItem1 = ed3Table->item(row, 0);
        QTableWidgetItem *edLineItem1 = ed3Table->item(row, 2);
        if (nameItem1 && edLineItem1) {
            QString modelName = nameItem1->text().trimmed();
            if (!modelName.isEmpty()) {
                ed3LineCount[modelName] = edLineItem1->text().toInt();
            }
        }
        
        // 第二组：第3列是车型名称，第5列是ED线数量
        QTableWidgetItem *nameItem2 = ed3Table->item(row, 3);
        QTableWidgetItem *edLineItem2 = ed3Table->item(row, 5);
        if (nameItem2 && edLineItem2) {
            QString modelName = nameItem2->text().trimmed();
            if (!modelName.isEmpty()) {
                ed3LineCount[modelName] = edLineItem2->text().toInt();
            }
        }
        
        // 第三组：第6列是车型名称，第8列是ED线数量
        QTableWidgetItem *nameItem3 = ed3Table->item(row, 6);
        QTableWidgetItem *edLineItem3 = ed3Table->item(row, 8);
        if (nameItem3 && edLineItem3) {
            QString modelName = nameItem3->text().trimmed();
            if (!modelName.isEmpty()) {
                ed3LineCount[modelName] = edLineItem3->text().toInt();
            }
        }
    }
    
    // 构建库区数据映射（按车型代码）
    QMap<QString, WarehouseArea> warehouseMap;
    for (const WarehouseArea &warehouse : warehouses) {
        warehouseMap[warehouse.modelCode] = warehouse;
    }
    
    // 构建总装交换次数映射（按车型名称）
    QMap<QString, int> assemblyExchangeCount;
    QTableWidget *pickupTable = ui->tableWidget_assembly_pickup;
    for (int row = 0; row < pickupTable->rowCount(); row++) {
        QTableWidgetItem *nameItem = pickupTable->item(row, 0);
        QTableWidgetItem *exchangeItem = pickupTable->item(row, 2);
        if (nameItem && exchangeItem) {
            QString modelName = nameItem->text();
            int exchangeCount = exchangeItem->text().toInt();
            assemblyExchangeCount[modelName] = exchangeCount;
        }
    }
    
    // 构建JSON数据
    QJsonObject rootObj;
    rootObj["action"] = "show";
    rootObj["type"] = "Model Statistics Information";
    rootObj["timestamp"] = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
    
    QJsonObject dataObj;
    QJsonArray modelsArray;
    
    // 处理所有车型
    for (const ModelManager::ModelInfo &model : allModels) {
        QString modelCode = model.code;
        QString modelName = model.name;
        
        QJsonObject modelObj;
        modelObj["modelCode"] = modelCode;
        modelObj["modelName"] = modelName;
        
        // 实滑槽出次数
        modelObj["agtFullOutCount"] = agtFullOutCount.value(modelCode, 0);
        
        // 空滑槽入次数
        modelObj["agtEmptyInCount"] = agtEmptyInCount.value(modelCode, 0);
        
        // ED2进入次数
        modelObj["ed2EntryCount"] = ed2EntryCount.value(modelName, 0);
        
        // ED2线数量
        modelObj["ed2LineCount"] = ed2LineCount.value(modelName, 0);
        
        // ED2取出次数
        modelObj["ed2ExitCount"] = ed2ExitCount.value(modelName, 0);
        
        // ED3进入次数
        modelObj["ed3EntryCount"] = ed3EntryCount.value(modelName, 0);
        
        // ED3线数量
        modelObj["ed3LineCount"] = ed3LineCount.value(modelName, 0);
        
        // ED3取出次数
        modelObj["ed3ExitCount"] = ed3ExitCount.value(modelName, 0);
        
        // 库区实托盘数量
        WarehouseArea warehouse = warehouseMap.value(modelCode);
        modelObj["warehouseFullTrayCount"] = warehouse.fullTrayCount;
        
        // 库区空托盘数量
        modelObj["warehouseEmptyTrayCount"] = warehouse.emptyTrayCount;
        
        // 总装交换次数
        modelObj["assemblyExchangeCount"] = assemblyExchangeCount.value(modelName, 0);
        
        modelsArray.append(modelObj);
    }
    
    dataObj["models"] = modelsArray;
    rootObj["data"] = dataObj;
    
    QJsonDocument jsonDoc(rootObj);
    QString jsonData = jsonDoc.toJson(QJsonDocument::Compact);
    
    m_serverTcpWorkerThread->sendString(jsonData);
    
    qCInfo(logData) << QString("车型统计信息已发送（共%1个车型）").arg(allModels.size());
}

// ==================== AGT指令TCP服务端相关方法 ====================

void MainWindow::startAgtTcpServer()
{
    if (m_agtTcpServer->isListening()) {
        qCInfo(logData) << "AGT指令TCP服务端已在运行";
        return;
    }
    
    // 默认端口8888，可以根据需要修改
    quint16 port = 8888;
    
    if (m_agtTcpServer->listen(QHostAddress::Any, port)) {
        qCInfo(logData) << QString("AGT指令TCP服务端启动成功，端口: %1").arg(port);
    } else {
        qCWarning(logData) << QString("AGT指令TCP服务端启动失败，端口: %1, 错误: %2")
                           .arg(port).arg(m_agtTcpServer->errorString());
    }
}

void MainWindow::stopAgtTcpServer()
{
    // 断开所有客户端
    for (QTcpSocket *client : m_agtClients) {
        client->disconnectFromHost();
        if (client->state() != QAbstractSocket::UnconnectedState) {
            client->waitForDisconnected(1000);
        }
        client->deleteLater();
    }
    m_agtClients.clear();
    
    // 停止服务器
    if (m_agtTcpServer->isListening()) {
        m_agtTcpServer->close();
        qCInfo(logData) << "AGT指令TCP服务端已停止";
    }
}

void MainWindow::onAgtTcpServerNewConnection()
{
    QTcpSocket *client = m_agtTcpServer->nextPendingConnection();
    if (client) {
        QDateTime now = QDateTime::currentDateTime();
        if (m_agtClients.isEmpty() && !m_agtFirstClientConnectedTime.isValid()) {
            m_agtFirstClientConnectedTime = now;
        }
        m_agtLastClientConnectedTime = now;
        m_agtClients.append(client);
        connect(client, &QTcpSocket::disconnected, this, &MainWindow::onAgtTcpClientDisconnected);
        connect(client, &QTcpSocket::readyRead, this, &MainWindow::onAgtTcpClientDataReceived);
        
        qCInfo(logData) << QString("新客户端连接到AGT指令服务端，IP: %1, 端口: %2, 当前客户端数: %3")
                       .arg(client->peerAddress().toString())
                       .arg(client->peerPort())
                       .arg(m_agtClients.size());

        sendAssemblyRecordsFullSnapshotToClient(client);
    }
}

void MainWindow::onAgtTcpClientDisconnected()
{
    QTcpSocket *client = qobject_cast<QTcpSocket*>(sender());
    if (client) {
        QString clientAddr = client->peerAddress().toString();
        qCInfo(logData) << QString("客户端断开AGT指令服务端连接，IP: %1").arg(clientAddr);
        if (m_agtFirstClientConnectedTime.isValid()) {
            m_agtClientDisconnectCount++;
            ConnectionDisconnectLog::log("AGT客户端", m_agtClientDisconnectCount,
                                         m_agtFirstClientConnectedTime,
                                         m_agtLastClientConnectedTime,
                                         QString("IP: %1").arg(clientAddr));
        }
        m_agtClients.removeAll(client);
        client->deleteLater();
        qCInfo(logData) << QString("当前客户端数: %1").arg(m_agtClients.size());
    }
}

void MainWindow::onAgtTcpClientDataReceived()
{
    QTcpSocket *client = qobject_cast<QTcpSocket*>(sender());
    if (client) {
        QByteArray data = client->readAll();
        qCInfo(logData) << QString("收到客户端数据，大小: %1 字节，IP: %2")
                       .arg(data.size())
                       .arg(client->peerAddress().toString());
        // 如果需要处理客户端发送的数据，可以在这里添加处理逻辑
    }
}

void MainWindow::sendAgtDataToClients(const QByteArray &data)
{
    if (m_agtClients.isEmpty()) {
        qCDebug(logData) << "没有连接的客户端，无法发送数据";
        return;
    }
    
    // 向所有连接的客户端发送数据
    int successCount = 0;
    int failCount = 0;
    
    for (QTcpSocket *client : m_agtClients) {
        if (client->state() == QAbstractSocket::ConnectedState) {
            qint64 bytesWritten = client->write(data);
            if (bytesWritten == data.size()) {
                client->flush();  // 立即刷新缓冲区
                successCount++;
            } else {
                qCWarning(logData) << QString("数据发送不完整，已发送: %1 字节，总大小: %2 字节")
                                  .arg(bytesWritten).arg(data.size());
                failCount++;
            }
        } else {
            failCount++;
        }
    }
    
    if (successCount > 0) {
        qCInfo(logData) << QString("AGT数据已发送到 %1 个客户端，失败: %2 个")
                       .arg(successCount).arg(failCount);
    } else {
        qCWarning(logData) << QString("AGT数据发送失败，所有客户端都无法发送");
    }
}

// 历史记录搜索功能实现
void MainWindow::onHistorySearchClicked()
{
    qCInfo(logData) << "历史记录搜索按钮被点击";
    
    // 获取时间范围
    QDateTime startTime = ui->dateTimeEdit_history_start->dateTime();
    QDateTime endTime = ui->dateTimeEdit_history_end->dateTime();
    
    // 验证时间范围
    if (startTime > endTime) {
        QMessageBox::warning(this, "警告", "开始时间不能大于结束时间！");
        return;
    }
    
    // 清空历史记录表格
    ui->tableWidget_history_records->setRowCount(0);
    
    // 清除筛选条件（因为表格结构可能改变，列数不同）
    clearFilter(ui->tableWidget_history_records);
    m_historyFilters.clear();
    // 更新表头样式，移除筛选标记
    updateTableHeaderStyle(ui->tableWidget_history_records);
    
    // 根据选择的记录类型加载数据
    if (ui->radioButton_agt_slot_history->isChecked()) {
        // 加载AGT滑槽记录
        QList<AgtSlotRecord> records = m_database->loadAgtSlotRecordsByTimeRange(startTime, endTime);
        
        // 设置表格列
        QStringList headers;
        headers << "记录时间" << "滑槽号" << "车型代码" << "车型名称" << "状态";
        ui->tableWidget_history_records->setColumnCount(headers.size());
        ui->tableWidget_history_records->setHorizontalHeaderLabels(headers);
        
        // 设置列宽（记录时间列宽一点，确保完整显示）
        ui->tableWidget_history_records->setColumnWidth(0, 180);  // 记录时间
        ui->tableWidget_history_records->setColumnWidth(1, 80);   // 滑槽号
        ui->tableWidget_history_records->setColumnWidth(2, 100);  // 车型代码
        ui->tableWidget_history_records->setColumnWidth(3, 150);  // 车型名称
        ui->tableWidget_history_records->setColumnWidth(4, 100);  // 状态
        
        // 填充数据（与AGT滑槽界面一致：按时间升序遍历，每次插入第0行，最新在上）
        for (const AgtSlotRecord &record : records) {
            ui->tableWidget_history_records->insertRow(0);
            ui->tableWidget_history_records->setItem(0, 0, new QTableWidgetItem(record.recordTime.toString("yyyy-MM-dd HH:mm:ss")));
            ui->tableWidget_history_records->setItem(0, 1, new QTableWidgetItem(QString::number(record.slotNumber)));
            ui->tableWidget_history_records->setItem(0, 2, new QTableWidgetItem(record.modelCode));
            ui->tableWidget_history_records->setItem(0, 3, new QTableWidgetItem(record.modelName));
            ui->tableWidget_history_records->setItem(0, 4, new QTableWidgetItem(record.status));
        }
        
        qCInfo(logData) << QString("加载了%1条AGT滑槽记录").arg(records.size());
        
        // 更新统计信息
        updateHistoryStatistics(records);
        
    } else if (ui->radioButton_ed_data_history->isChecked()) {
        // 加载电泳数据记录（ED2和ED3合并）
        QList<TrayRecord> ed2Records = m_database->loadTrayRecordsByTimeRange(startTime, endTime, "ED2");
        QList<TrayRecord> ed3Records = m_database->loadTrayRecordsByTimeRange(startTime, endTime, "ED3");
        
        // 设置表格列
        QStringList headers;
        headers << "记录时间" << "产线" << "位置" << "车型代码" << "车型名称" << "数量" << "状态";
        ui->tableWidget_history_records->setColumnCount(headers.size());
        ui->tableWidget_history_records->setHorizontalHeaderLabels(headers);
        
        // 填充ED2数据
        for (const TrayRecord &record : ed2Records) {
            int row = ui->tableWidget_history_records->rowCount();
            ui->tableWidget_history_records->insertRow(row);
            
            ui->tableWidget_history_records->setItem(row, 0, new QTableWidgetItem(record.recordTime.toString("yyyy-MM-dd HH:mm:ss")));
            ui->tableWidget_history_records->setItem(row, 1, new QTableWidgetItem("ED2"));
            ui->tableWidget_history_records->setItem(row, 2, new QTableWidgetItem(record.position));
            ui->tableWidget_history_records->setItem(row, 3, new QTableWidgetItem(record.modelCode));
            ui->tableWidget_history_records->setItem(row, 4, new QTableWidgetItem(record.modelType));
            ui->tableWidget_history_records->setItem(row, 5, new QTableWidgetItem(QString::number(record.quantity)));
            ui->tableWidget_history_records->setItem(row, 6, new QTableWidgetItem(record.status));
        }
        
        // 填充ED3数据
        for (const TrayRecord &record : ed3Records) {
            int row = ui->tableWidget_history_records->rowCount();
            ui->tableWidget_history_records->insertRow(row);
            
            ui->tableWidget_history_records->setItem(row, 0, new QTableWidgetItem(record.recordTime.toString("yyyy-MM-dd HH:mm:ss")));
            ui->tableWidget_history_records->setItem(row, 1, new QTableWidgetItem("ED3"));
            ui->tableWidget_history_records->setItem(row, 2, new QTableWidgetItem(record.position));
            ui->tableWidget_history_records->setItem(row, 3, new QTableWidgetItem(record.modelCode));
            ui->tableWidget_history_records->setItem(row, 4, new QTableWidgetItem(record.modelType));
            ui->tableWidget_history_records->setItem(row, 5, new QTableWidgetItem(QString::number(record.quantity)));
            ui->tableWidget_history_records->setItem(row, 6, new QTableWidgetItem(record.status));
        }
        
        qCInfo(logData) << QString("加载了%1条ED2记录和%2条ED3记录").arg(ed2Records.size()).arg(ed3Records.size());
        
        // 更新统计信息
        QList<TrayRecord> allRecords = ed2Records + ed3Records;
        updateHistoryStatistics(allRecords);
        
    } else if (ui->radioButton_assembly_history->isChecked()) {
        // 加载总装记录
        QList<AssemblyRecord> records = m_database->loadAssemblyRecordsByTimeRange(startTime, endTime);
        
        // 设置表格列
        QStringList headers;
        headers << "记录时间" << "车型代码" << "车型名称";
        ui->tableWidget_history_records->setColumnCount(headers.size());
        ui->tableWidget_history_records->setHorizontalHeaderLabels(headers);
        
        // 设置列宽（记录时间列加宽，确保完整显示）
        ui->tableWidget_history_records->setColumnWidth(0, 180);  // 记录时间（加宽）
        ui->tableWidget_history_records->setColumnWidth(1, 100);  // 车型代码
        ui->tableWidget_history_records->setColumnWidth(2, 150);  // 车型名称
        
        // 填充数据
        for (const AssemblyRecord &record : records) {
            int row = ui->tableWidget_history_records->rowCount();
            ui->tableWidget_history_records->insertRow(row);
            
            ui->tableWidget_history_records->setItem(row, 0, new QTableWidgetItem(record.recordDateTime.toString("yyyy-MM-dd HH:mm:ss")));
            ui->tableWidget_history_records->setItem(row, 1, new QTableWidgetItem(record.modelCode));
            ui->tableWidget_history_records->setItem(row, 2, new QTableWidgetItem(record.modelName));
        }
        
        qCInfo(logData) << QString("加载了%1条总装记录").arg(records.size());
        
        // 更新统计信息
        updateHistoryStatistics(records);
    }
    
    statusBar()->showMessage(QString("搜索完成，共%1条记录").arg(ui->tableWidget_history_records->rowCount()), 3000);
}

// 更新历史记录统计信息（AGT滑槽记录）
void MainWindow::updateHistoryStatistics(const QList<AgtSlotRecord> &records)
{
    // 清空统计表格
    ui->tableWidget_statistics->setRowCount(0);
    
    // 设置统计表格列头（车型代码、车型名称、4种状态）
    QStringList headers;
    headers << "车型代码" << "车型名称" << "实托盘搬入" << "实托盘搬出" << "空托盘搬入" << "空托盘搬出";
    ui->tableWidget_statistics->setColumnCount(headers.size());
    ui->tableWidget_statistics->setHorizontalHeaderLabels(headers);
    
    // 统计每个车型的4种状态数量
    // 使用车型代码作为key，存储该车型的4种状态数量
    QMap<QString, QMap<QString, int>> modelStatusCounts;  // 车型代码 -> (状态 -> 数量)
    QMap<QString, QString> modelNames;  // 车型代码 -> 车型名称
    
    for (const AgtSlotRecord &record : records) {
        QString modelCode = record.modelCode;
        QString modelName = record.modelName;
        QString status = record.status;
        
        // 保存车型名称
        if (!modelNames.contains(modelCode)) {
            modelNames[modelCode] = modelName;
        }
        
        // 统计该车型该状态的数量
        modelStatusCounts[modelCode][status]++;
    }
    
    // 填充统计表格
    for (auto it = modelStatusCounts.begin(); it != modelStatusCounts.end(); ++it) {
        QString modelCode = it.key();
        QString modelName = modelNames[modelCode];
        QMap<QString, int> statusCounts = it.value();
        
        int row = ui->tableWidget_statistics->rowCount();
        ui->tableWidget_statistics->insertRow(row);
        
        // 车型代码
        ui->tableWidget_statistics->setItem(row, 0, new QTableWidgetItem(modelCode));
        // 车型名称
        ui->tableWidget_statistics->setItem(row, 1, new QTableWidgetItem(modelName));
        // 4种状态的数量
        ui->tableWidget_statistics->setItem(row, 2, new QTableWidgetItem(QString::number(statusCounts.value("实托盘搬入", 0))));
        ui->tableWidget_statistics->setItem(row, 3, new QTableWidgetItem(QString::number(statusCounts.value("实托盘搬出", 0))));
        ui->tableWidget_statistics->setItem(row, 4, new QTableWidgetItem(QString::number(statusCounts.value("空托盘搬入", 0))));
        ui->tableWidget_statistics->setItem(row, 5, new QTableWidgetItem(QString::number(statusCounts.value("空托盘搬出", 0))));
    }
}

// 更新历史记录统计信息（电泳数据记录）
void MainWindow::updateHistoryStatistics(const QList<TrayRecord> &records)
{
    // 清空统计表格
    ui->tableWidget_statistics->setRowCount(0);
    
    // 设置统计表格列头（车型代码、车型名称、3种状态）
    QStringList headers;
    headers << "车型代码" << "车型名称" << "进入" << "取出" << "异常";
    ui->tableWidget_statistics->setColumnCount(headers.size());
    ui->tableWidget_statistics->setHorizontalHeaderLabels(headers);
    
    // 统计每个车型的3种状态数量
    // 使用车型代码作为key，存储该车型的3种状态数量
    QMap<QString, QMap<QString, int>> modelStatusCounts;  // 车型代码 -> (状态 -> 数量)
    QMap<QString, QString> modelNames;  // 车型代码 -> 车型名称
    
    for (const TrayRecord &record : records) {
        QString modelCode = record.modelCode;
        QString modelName = record.modelType;
        QString status = record.status;
        
        // 保存车型名称
        if (!modelNames.contains(modelCode)) {
            modelNames[modelCode] = modelName;
        }
        
        // 统计该车型该状态的数量
        modelStatusCounts[modelCode][status]++;
    }
    
    // 填充统计表格
    for (auto it = modelStatusCounts.begin(); it != modelStatusCounts.end(); ++it) {
        QString modelCode = it.key();
        QString modelName = modelNames[modelCode];
        QMap<QString, int> statusCounts = it.value();
        
        int row = ui->tableWidget_statistics->rowCount();
        ui->tableWidget_statistics->insertRow(row);
        
        // 车型代码
        ui->tableWidget_statistics->setItem(row, 0, new QTableWidgetItem(modelCode));
        // 车型名称
        ui->tableWidget_statistics->setItem(row, 1, new QTableWidgetItem(modelName));
        // 3种状态的数量
        ui->tableWidget_statistics->setItem(row, 2, new QTableWidgetItem(QString::number(statusCounts.value("进入", 0))));
        ui->tableWidget_statistics->setItem(row, 3, new QTableWidgetItem(QString::number(statusCounts.value("取出", 0))));
        ui->tableWidget_statistics->setItem(row, 4, new QTableWidgetItem(QString::number(statusCounts.value("异常", 0))));
    }
}

// 更新历史记录统计信息（总装记录）
void MainWindow::updateHistoryStatistics(const QList<AssemblyRecord> &records)
{
    // 清空统计表格
    ui->tableWidget_statistics->setRowCount(0);
    
    // 设置统计表格列头（默认方式：车型代码、车型名称、统计数量）
    QStringList headers;
    headers << "车型代码" << "车型名称" << "统计数量";
    ui->tableWidget_statistics->setColumnCount(headers.size());
    ui->tableWidget_statistics->setHorizontalHeaderLabels(headers);
    
    // 统计每个车型的数量
    QMap<QString, int> modelCounts;  // 车型代码 -> 数量
    QMap<QString, QString> modelNames;  // 车型代码 -> 车型名称
    
    for (const AssemblyRecord &record : records) {
        QString modelCode = record.modelCode;
        QString modelName = record.modelName;
        
        modelCounts[modelCode]++;
        if (!modelNames.contains(modelCode)) {
            modelNames[modelCode] = modelName;
        }
    }
    
    // 计算总数量
    int totalCount = 0;
    
    // 填充统计表格
    for (auto it = modelCounts.begin(); it != modelCounts.end(); ++it) {
        QString modelCode = it.key();
        int count = it.value();
        QString modelName = modelNames[modelCode];
        
        // 累加总数量
        totalCount += count;
        
        int row = ui->tableWidget_statistics->rowCount();
        ui->tableWidget_statistics->insertRow(row);
        
        ui->tableWidget_statistics->setItem(row, 0, new QTableWidgetItem(modelCode));
        ui->tableWidget_statistics->setItem(row, 1, new QTableWidgetItem(modelName));
        ui->tableWidget_statistics->setItem(row, 2, new QTableWidgetItem(QString::number(count)));
    }
    
    // 添加总计行（车型代码和车型名称为空，统计数量显示总和）
    if (modelCounts.size() > 0) {
        int row = ui->tableWidget_statistics->rowCount();
        ui->tableWidget_statistics->insertRow(row);
        
        // 车型代码写"合计"
        QTableWidgetItem *codeItem = new QTableWidgetItem("合计");
        QFont codeFont = codeItem->font();
        codeFont.setBold(true);
        codeItem->setFont(codeFont);
        ui->tableWidget_statistics->setItem(row, 0, codeItem);
        
        // 车型名称写"合计"
        QTableWidgetItem *nameItem = new QTableWidgetItem("合计");
        QFont nameFont = nameItem->font();
        nameFont.setBold(true);
        nameItem->setFont(nameFont);
        ui->tableWidget_statistics->setItem(row, 1, nameItem);
        
        // 统计数量显示总和
        QTableWidgetItem *totalItem = new QTableWidgetItem(QString::number(totalCount));
        // 设置总计行为粗体以突出显示
        QFont font = totalItem->font();
        font.setBold(true);
        totalItem->setFont(font);
        ui->tableWidget_statistics->setItem(row, 2, totalItem);
    }
}




