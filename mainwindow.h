#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTableWidgetItem>
#include <QMessageBox>
#include <QFileDialog>
#include <QTextStream>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QLabel>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QProgressBar>
#include <QMenuBar>
#include <QMenu>
#include <QStatusBar>
#include <QAction>
#include <QStringConverter>
#include <QColorDialog>
#include <QColor>
#include <QBrush>
#include <QTimer>
#include <QHeaderView>
#include <QMenu>
#include <QSet>
#include <QDateEdit>
#include <QDate>
#include <QTime>
#include <QDateTime>
#include "connectiondisconnectlog.h"
#include "datamodel.h"
#include "ed2linewidget.h"
#include "modelmanager.h"
#include "tcpclient.h"
#include "tcpworkerthread.h"
#include "database.h"
#include "positioneditdialog.h"
#include "multiheader.h"
#include <QTcpServer>
#include <QTcpSocket>

// 前向声明
struct WarehouseArea;

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

public slots:
    /** 单实例：将已打开的主窗口提到前台并显示 */
    void bringToForeground();

protected:
    void closeEvent(QCloseEvent *event) override;  // 重写关闭事件，需要密码验证

private slots:
    void onAddRecord();
    void onClearTable();
    void onExportData();
    void onExit();
    void onRecordAdded(const DataModel::TrayRecord &record);
    void onRecordsCleared();
    void onRecordCountChanged(int count);
    void onED2DataExited(const QString &modelType, const QString &trayType);
    void onED2DataExitedWithStatus(const QString &modelType, const QString &trayType, const QString &status);  // ED2带状态的退出处理
    void onED2PositionDoubleClicked(int position);  // ED2位置双击处理
    
    // ED3数据相关槽函数
    void onED3RecordAdded(const DataModel::TrayRecord &record);
    void onED3RecordsCleared();
    void onED3RecordCountChanged(int count);
    void onED3DataExited(const QString &modelType, const QString &trayType);
    void onED3DataExitedWithStatus(const QString &modelType, const QString &trayType, const QString &status);  // ED3带状态的退出处理
    void onED3PositionDoubleClicked(int position);  // ED3位置双击处理
    void onAddModel();
    void onClearModels();
    void onEditModelsClicked();  // 修改车型按钮点击（需要密码验证）
    void onModelCellChanged(int row, int column);  // 车型表格单元格变化
    void onModelAdded(const ModelManager::ModelInfo &model);
    void onModelRemoved(const QString &code);
    void onModelUpdated(const ModelManager::ModelInfo &model);
    void onModelsCleared();
    void onConnectToServer();
    void onDisconnectFromServer();
    void onConnectToServerConnection();  // 连接服务端
    void onDisconnectFromServerConnection();  // 断开服务端
    void onSaveTcpConfig();
    void onSaveServerConfig();  // 保存服务端配置
    void onSaveDatabaseConfig();  // 保存数据库配置到配置文件
    void onTestDatabaseConnection();  // 测试数据库连接
    void onDeleteRecordsBeforeDate();
    void onSaveShiftSettings();  // 保存班次时间设置
    void loadShiftSettings();  // 加载班次时间设置
    void getCurrentShiftTimeRange(QDateTime &startTime, QDateTime &endTime);  // 获取当前班次的时间范围
    bool getCurrentShift();  // 获取当前班次（true=早班, false=晚班）
    void checkShiftChange();  // 检测班次切换，如果切换则刷新表格
    void refreshTrayRecordsForCurrentShift();  // 刷新电泳数据记录表格，只显示当前班次的记录
    void onEditWarehouseClicked();  // 修改数量按钮点击
    void onChangePasswordClicked();  // 修改密码按钮点击
    void onResetPasswordClicked();  // 重置密码按钮点击
    void onHistorySearchClicked();  // 历史记录搜索按钮点击
    void onHistoryTableHeaderClicked(int column);  // 历史记录表格表头点击
    void onTcpConnected();
    void onTcpDisconnected();
    void onTcpDataReceived(const QByteArray &data);
    void onTcpError(const QString &error);
    void onTcpDataParsed(unsigned char status1, unsigned int value1, unsigned int value2,
                        unsigned char status2, unsigned int value3, unsigned int value4, const QString &timestamp);
    void onNewProtocolDataParsed(const QByteArray &agtSlots, const QList<unsigned int> &agtModelCodes,
                                 unsigned char ed2Status, unsigned int ed2EntryModelCode, unsigned int ed2ExitModelCode,
                                 unsigned char ed3Status, unsigned int ed3EntryModelCode, unsigned int ed3ExitModelCode,
                                 unsigned char assemblyStatus, unsigned int assembly1ModelCode, unsigned int assembly2ModelCode, unsigned int assembly3ModelCode,
                                 const QString &timestamp);
    void onConnectionStatusReceived(bool isConnected);
    
    // 服务端TCP连接相关槽函数
    void onServerTcpConnected();
    void onServerTcpDisconnected();
    void onServerTcpDataReceived(const QByteArray &data);
    void onServerTcpError(const QString &error);
    void onServerConnectionStatusReceived(bool isConnected);
    
    // 表格筛选相关槽函数
    void onTableHeaderClicked(int column);
    void onWarehouseTableHeaderClicked(int column);
    void onWarehouseTableHeaderDoubleClicked(int column);
    void onModelsTableHeaderClicked(int column);
    void onAgtSlotTableHeaderClicked(int column);
    void onAssemblyTableHeaderClicked(int column);
    void onED3TableHeaderClicked(int column);
    
    // 汇总统计筛选相关槽函数
    void onSummarySearchClicked();  // 搜索按钮点击
    void onSummaryFilterCleared();  // 清除筛选

private:
    void setupUI();
    void setupConnections();
    void setupTable();
    void updateStatus();
    void addTableRow(const DataModel::TrayRecord &record);
    void addED3TableRow(const DataModel::TrayRecord &record);
    QString getOperationText(const QString &position, const QString &trayType) const;
    void exportToCSV(const QString &filename);  // 导出数据到CSV文件（旧版本，保留兼容）
    void exportAgtSlotHistoryToCSV(const QString &filename, const QDateTime &startTime, const QDateTime &endTime);  // 导出AGT滑槽历史记录到CSV
    void exportTrayHistoryToCSV(const QString &filename, const QDateTime &startTime, const QDateTime &endTime);  // 导出电泳数据历史记录到CSV
    void exportAssemblyHistoryToCSV(const QString &filename, const QDateTime &startTime, const QDateTime &endTime);  // 导出总装历史记录到CSV
    void updateModelComboBox();
    void addModelTableRow(const ModelManager::ModelInfo &model);
    void removeModelTableRow(const QString &code);
    void updateModelTableRow(const ModelManager::ModelInfo &model);
    void updateAllInterfacesForModelChange(const QString &oldName, const QString &newName, 
                                          const QString &modelCode, int oldQuantity, int newQuantity);
    void updateTableModelNames(QTableWidget *table, const QString &oldName, const QString &newName, const QString &modelCode);
    void updateED2StatisticsTable();  // 更新ED2统计表格
    void updateED3StatisticsTable();  // 更新ED3统计表格
    void updateConnectionStatus();
    void updateServerConnectionStatus();
    void appendToCommunicationLog(const QString &message);
    void sendRecordToServer(const DataModel::TrayRecord &record);
    void sendAgtSlotRecordToServer(const AgtSlotRecord &record, int slotNumber);  // 发送AGT滑槽记录到服务端
    void sendAssemblyRecordToClients(const QString &modelName);  // 发送总装记录到客户端
    void sendAssemblyRecordsFullSnapshotToClient(QTcpSocket *client);  // 新客户端连接时发送当前班次总装记录全量
    
    // 数据库相关方法
    void initializeDatabase();
    void loadDataFromDatabase();
    void saveDataToDatabase();
    void saveTrayRecordToDatabase(const DataModel::TrayRecord &record);
    void saveModelInfoToDatabase(const ModelManager::ModelInfo &model);
    void savePositionDataToDatabase();
    void loadPositionDataFromDatabase();
    void saveED3PositionDataToDatabase();
    void loadED3PositionDataFromDatabase();
    void saveTcpConfigToDatabase();
    void loadTcpConfigFromDatabase();
    void saveServerConfigToDatabase();
    void saveShiftSettingsToDatabase();  // 退出时保存班次时间设置（从当前UI写入数据库）
    void loadServerConfigFromDatabase();
    void saveDatabaseConfigToFile(const QString &hostName, int port, const QString &databaseName, const QString &userName, const QString &password);  // 保存数据库配置到配置文件
    void loadDatabaseConfigFromFile();  // 从配置文件加载数据库配置
    void saveWarehouseAreaToDatabase(const WarehouseArea &warehouse);
    void loadWarehouseAreasFromDatabase();
    void addWarehouseTableRow(const WarehouseArea &warehouse);
    void updateWarehouseTableRow(const WarehouseArea &warehouse);
    void removeWarehouseTableRow(const QString &modelCode);
    void updateWarehouseOnEntry(const QString &modelName);  // ED进入时更新库区数据（ED线+1）
    void updateWarehouseOnExit(const QString &modelName, int trayCount = 1);  // 取出时更新库区数据（ED线-1，实托盘+1）
    void updateWarehouseEdLine(const QString &modelName, int delta);  // 更新库区ED线数量（delta为正数表示增加，负数表示减少）
    void updateWarehouseOnAgtEmptyTrayIn(const QString &modelName);  // AGT空托盘搬入时更新库区数据
    void updateWarehouseOnAssembly(const QString &modelName);  // 总装时更新库区数据
    void updateWarehouseOnBackup(const QString &modelName);  // BACKUP时更新库区数据（实托盘-1，数量减少，空托盘+1）
    void updateWarehouseEmptyTrayOnAbnormalExit(const QString &modelName);  // 异常取出时，如果设置了addEmptyTray标志，更新库区空托盘+1
    QString getEmptyTrayModelCode(const QString &modelCode);  // 获取空托盘应该更新的车型代码（31311和31312的空托盘都算在31310上）
    QString getEmptyTrayModelName(const QString &modelCode, const QString &modelName);  // 获取空托盘应该更新的车型名称（31311和31312的空托盘都算在31310上）
    void updateTotalItemColor(int row);  // 更新合计列的颜色（根据最大/最小在库比较）
    void loadPasswordFromDatabase();  // 从数据库加载密码
    QString getWarehousePassword();  // 获取库区管理密码
    void setupAgtSlotTable();  // 设置AGT滑槽记录表格
    void loadAgtSlotRecordsFromDatabase();  // 从数据库加载AGT滑槽记录
    void addAgtSlotRecordToTable(const AgtSlotRecord &record);  // 添加AGT滑槽记录到表格
    void saveAgtSlotRecordToDatabase(const AgtSlotRecord &record);  // 保存AGT滑槽记录到数据库
    void updateHistoryStatistics(const QList<AgtSlotRecord> &records);  // 更新历史记录统计信息（AGT滑槽）
    void updateHistoryStatistics(const QList<TrayRecord> &records);  // 更新历史记录统计信息（电泳数据）
    void updateHistoryStatistics(const QList<AssemblyRecord> &records);  // 更新历史记录统计信息（总装数据）
    void setupAssemblyTable();  // 设置总装记录表格
    void loadAssemblyRecordsFromDatabase();  // 从数据库加载总装记录
    void addAssemblyRecordToTable(const AssemblyRecord &record);  // 添加总装记录到表格
    void saveAssemblyRecordToDatabase(const AssemblyRecord &record);  // 保存总装记录到数据库
    void updateAssemblySummary();  // 更新总装记录汇总统计
    void updateSummaryModelComboBox();  // 更新汇总统计车型下拉框
    void updateAssemblyModelComboBox();  // 更新总装界面车型下拉框
    void updateAssemblyPickupTable();  // 更新总装引取表格
    void onPickupShiftToggleClicked(bool checked);  // 白班/夜班切换按钮点击
    void autoUpdatePickupShift();  // 根据当前时间自动更新班次
    void updateTableRecordForPosition(const QString &lineName, int position, const QString &oldModelName, const QString &newModelName, const QString &modelCode, int quantity, const QString &status);
    void updateTableRecordStatus(const QString &lineName, const QString &modelName, const QString &status);
    void updateTrayRecordInDatabase(const QString &lineName, int position, const QString &oldModelName, const QString &newModelName, const QString &modelCode, int quantity, const QString &status);
    void deleteTableRecordForPosition(const QString &lineName, int position, const QString &modelName);
    void deleteTrayRecordInDatabase(const QString &lineName, int position, const QString &modelName);
    void checkAndRemoveAbnormalExit(const QString &lineName);  // 检查并移除异常状态的出口数据
    void moveAllPositionsForward(const QString &lineName);  // 移动所有位置数据向前一个位置
    
    // 表格筛选相关方法
    void setupTableFilter();  // 设置表格筛选功能
    void showFilterMenu(QTableWidget *table, int column);  // 显示筛选菜单
    void applyFilter(QTableWidget *table, int column, const QString &filterValue);  // 应用筛选
    void clearFilter(QTableWidget *table);  // 清除所有筛选
    QStringList getUniqueColumnValues(QTableWidget *table, int column);  // 获取列的唯一值列表
    void updateTableHeaderStyle(QTableWidget *table);  // 更新表头样式，显示筛选状态
    QMap<int, QString>* getFiltersForTable(QTableWidget *table);  // 获取表格对应的筛选映射
    bool isDateTimeColumn(QTableWidget *table, int column);  // 判断列是否是日期时间列
    QString extractDateFromDateTime(const QString &dateTimeStr);  // 从日期时间字符串中提取日期部分

    // UI组件
    Ui::MainWindow *ui;
    
    // 数据模型
    DataModel *m_dataModel;      // ED2数据模型
    DataModel *m_dataModelED3;  // ED3数据模型
    
    // 车型管理器
    ModelManager *m_modelManager;
    
    // TCP客户端
    TcpWorkerThread *m_tcpWorkerThread;  // TCP工作线程（PLC连接）
    TcpWorkerThread *m_serverTcpWorkerThread;  // 服务端TCP工作线程
    
    // AGT指令TCP服务端（用于向客户端发送AGT滑槽指令）
    QTcpServer *m_agtTcpServer;  // TCP服务端
    QList<QTcpSocket*> m_agtClients;  // 连接的客户端列表
    
    // 数据库
    Database *m_database;
    
    // 状态信息
    int m_totalRecords;      // ED2记录总数
    int m_totalRecordsED3;   // ED3记录总数
    
    // 数据加载标志
    bool m_isLoadingData;
    
    // 取出时的状态信息（用于表格显示）
    QString m_ed2ExitStatus;  // ED2取出时的状态
    QString m_ed3ExitStatus;  // ED3取出时的状态
    QMap<QString, QString> m_ed2RecordStatusMap;  // 保存ED2记录的状态（key: recordTime+modelType+operation）
    QMap<QString, QString> m_ed3RecordStatusMap;  // 保存ED3记录的状态（key: recordTime+modelType+operation）
    QMap<QString, bool> m_ed2ExitAddEmptyTrayMap;  // 保存ED2异常取出时的addEmptyTray标志（key: modelType）
    QMap<QString, bool> m_ed3ExitAddEmptyTrayMap;  // 保存ED3异常取出时的addEmptyTray标志（key: modelType）
    
    // 表格筛选相关
    QMap<int, QString> m_ed2Filters;  // ED2表格的筛选条件（列索引 -> 筛选值）
    QMap<int, QString> m_ed3Filters;  // ED3表格的筛选条件（列索引 -> 筛选值）
    QMap<int, QString> m_warehouseFilters;  // 库区管理表格的筛选条件（列索引 -> 筛选值）
    QTimer m_warehouseFilterTimer;
    int m_pendingWarehouseColumn = -1;
    QMap<int, QString> m_modelsFilters;  // 车型管理表格的筛选条件（列索引 -> 筛选值）
    QMap<int, QString> m_agtSlotFilters;  // AGT滑槽记录表格的筛选条件（列索引 -> 筛选值）（已废弃，改用4个独立表格）
    QMap<int, QString> m_agtSlotFullInFilters;  // AGT滑槽实托盘搬入表格的筛选条件
    QMap<int, QString> m_agtSlotFullOutFilters;  // AGT滑槽实托盘搬出表格的筛选条件
    QMap<int, QString> m_agtSlotEmptyInFilters;  // AGT滑槽空托盘搬入表格的筛选条件
    QMap<int, QString> m_agtSlotEmptyOutFilters;  // AGT滑槽空托盘搬出表格的筛选条件
    QMap<int, QString> m_assemblyFilters;  // 总装记录表格的筛选条件（列索引 -> 筛选值）
    QMap<int, QString> m_historyFilters;  // 历史记录表格的筛选条件（列索引 -> 筛选值）
    
    // 汇总统计独立筛选条件（与表格筛选分离）
    QDateTime m_summaryStartTime;  // 汇总统计的开始时间筛选条件
    QDateTime m_summaryEndTime;  // 汇总统计的结束时间筛选条件
    QString m_summaryModelFilter;  // 汇总统计的车型筛选条件
    bool m_summarySearchPerformed;  // 是否已执行搜索
    
    // 库区管理编辑权限
    bool m_warehouseEditEnabled;  // 库区表格是否可编辑
    QString m_warehousePassword;  // 库区管理密码（从数据库加载，用户设置的密码）
    static const QString DEFAULT_WAREHOUSE_PASSWORD;  // 默认密码（底层不可修改）
    int m_previousTabIndex;  // 上一个标签页索引（用于系统设置密码验证失败时切换回去）
    bool m_isVerifyingPassword;  // 是否正在验证密码（避免递归调用）
    
    // 车型管理编辑权限
    bool m_modelEditEnabled;  // 车型表格是否可编辑
    void setWarehouseTableEditable(bool editable);  // 设置库区表格是否可编辑
    void onTabChanged(int index);  // 标签页切换事件
    bool validateWarehousePassword(const QString &password);  // 验证密码（接受默认密码或用户设置的密码）
    
    // TCP连接状态缓存（用于快速查询，避免跨线程调用）
    bool m_tcpConnected;  // PLC连接状态
    bool m_serverTcpConnected;  // 服务端连接状态
    // 连接断开记录（从首次连接后开始统计，写入独立日志 connection_disconnect_yyyy-MM-dd.log）
    QDateTime m_plcFirstConnectedTime;       // PLC 首次连接时间
    QDateTime m_plcLastConnectedTime;        // PLC 上一次连接时间（每次连接时更新，断开时用于日志）
    int m_plcDisconnectCount;                // PLC 断开次数
    QDateTime m_serverFirstConnectedTime;    // 服务端首次连接时间
    QDateTime m_serverLastConnectedTime;     // 服务端上一次连接时间
    int m_serverDisconnectCount;             // 服务端断开次数
    QDateTime m_agtFirstClientConnectedTime; // AGT 首次有客户端连接时间
    QDateTime m_agtLastClientConnectedTime;  // AGT 上一次有客户端连接时间
    int m_agtClientDisconnectCount;          // AGT 客户端断开次数
    
    // 总装引取班次
    bool m_pickupIsDayShift;  // true=白班, false=夜班
    bool m_pickupShiftAutoMode;  // true=自动模式, false=手动模式
    QTimer *m_pickupShiftTimer;  // 定时器，用于自动切换班次
    
    // 班次切换检测
    bool m_currentShiftIsDayShift;  // 当前班次（true=早班, false=晚班），用于检测班次切换
    QTimer *m_shiftCheckTimer;  // 定时器，用于检测班次切换
    
    // 定时上报相关
    QTimer *m_reportTimer;  // 定时上报定时器
    int m_reportStep;       // 当前上报步骤（0=槽位, 1=统计, 2=库区, 3=引取）
    
    // 服务端心跳包相关
    QTimer *m_serverHeartbeatTimer;       // 心跳发送定时器（30秒间隔）
    QTimer *m_serverHeartbeatResponseTimer;  // 响应超时定时器（单次10秒）
    int m_serverHeartbeatRetryCount;       // 当前重发次数（0-3）
    QByteArray m_serverTcpJsonBuffer;      // 服务端 JSON 接收缓冲（处理粘包/分包）
    
    // PLC状态跟踪（用于去重，避免重复处理相同状态）
    QList<unsigned char> m_lastAgtSlotStatuses;  // AGT滑槽6个字节的上一次状态
    unsigned char m_lastEd2Status;  // ED2状态的上一次值
    unsigned char m_lastEd3Status;  // ED3状态的上一次值
    unsigned char m_lastAssemblyStatus;  // 总装状态的上一次值
    
private slots:
    void onReportTimerTimeout();  // 定时器超时处理
    void onShiftCheckTimerTimeout();  // 班次检测定时器超时处理
    void onServerHeartbeatTimerTimeout();      // 服务端心跳发送定时器超时
    void onServerHeartbeatResponseTimerTimeout();  // 服务端心跳响应超时
    
private:
    void sendSlotInfoToServer();           // 发送槽位信息
    void sendStatisticsToServer();        // 发送统计信息
    void sendWarehouseInfoToServer();      // 发送库区管理信息
    void sendAssemblyPickupToServer();     // 发送总装引取信息
    void sendModelStatisticsToServer();  // 发送车型统计信息（所有车型一次性发送）
    void startPeriodicReport();            // 启动定时上报
    void stopPeriodicReport();             // 停止定时上报
    void applyVehiclePartsFromServer(const QJsonArray &databody);  // 服务端 vehicleparts 整包同步车型
    void ensureWarehouseRowsForAllModels();  // 确保库区存在所有车型行
    void processServerJsonPayload(const QByteArray &jsonBytes);  // 解析并处理服务端 JSON
    
    // AGT指令TCP服务端相关方法
    void startAgtTcpServer();             // 启动AGT指令TCP服务端
    void stopAgtTcpServer();               // 停止AGT指令TCP服务端
    void onAgtTcpServerNewConnection();    // 新客户端连接
    void onAgtTcpClientDisconnected();    // 客户端断开连接
    void onAgtTcpClientDataReceived();    // 接收客户端数据
    void sendAgtDataToClients(const QByteArray &data);  // 向所有客户端发送数据
};

#endif // MAINWINDOW_H
