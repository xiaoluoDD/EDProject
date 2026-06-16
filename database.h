#ifndef DATABASE_H
#define DATABASE_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDateTime>
#include <QString>
#include <QColor>
#include <QList>

// 前向声明
struct TrayRecord;
struct ModelInfo;
struct PositionData;
struct TcpConfig;
struct ServerConfig;
struct WarehouseArea;
struct AgtSlotRecord;
struct AssemblyRecord;

// MySQL连接配置结构
struct DatabaseConfig {
    QString hostName;
    int port;
    QString databaseName;
    QString userName;
    QString password;
    
    DatabaseConfig() : hostName("localhost"), port(3306), databaseName("edproject"), 
                       userName("edproject_user1"), password("123456") {}
};

class Database : public QObject
{
    Q_OBJECT

public:
    explicit Database(QObject *parent = nullptr);
    ~Database();

    // 数据库初始化
    bool initialize();
    bool createTables();
    
    // 检查数据库是否打开
    bool isOpen() const;
    
    // 设置数据库配置
    void setConfig(const DatabaseConfig &config);
    DatabaseConfig getConfig() const;
    
    // 数据记录表操作（根据lineName操作不同的表：ED2或ED3）
    bool saveTrayRecord(const TrayRecord &record, const QString &lineName = "ED2");
    bool updateTrayRecord(int recordId, const TrayRecord &record, const QString &lineName = "ED2");
    bool deleteTrayRecord(int recordId, const QString &lineName = "ED2");
    bool deleteTrayRecordsBeforeDate(const QDateTime &date, const QString &lineName = "ED2");  // 删除指定日期之前的记录
    QList<TrayRecord> loadTrayRecords(const QString &lineName = "ED2");
    QList<TrayRecord> loadTrayRecordsByTimeRange(const QDateTime &startTime, const QDateTime &endTime, const QString &lineName = "ED2");
    bool clearTrayRecords(const QString &lineName = "ED2");
    
    // 车型管理表操作
    bool saveModelInfo(const ModelInfo &model);
    QList<ModelInfo> loadModelInfos();
    bool updateModelInfo(const ModelInfo &model);
    bool deleteModelInfo(const QString &code);
    bool clearModelInfos();
    
    // 可视化数据表操作（根据lineName操作不同的表：ED2或ED3）
    bool savePositionData(const PositionData &data, int position, const QString &lineName = "ED2");
    QList<PositionData> loadPositionData(const QString &lineName = "ED2");
    bool clearPositionData(const QString &lineName = "ED2");
    bool deletePositionData(int position, const QString &lineName = "ED2");  // 删除指定位置的数据
    bool clearPositionDataRange(int minPosition, int maxPosition, const QString &lineName = "ED2");  // 清空指定范围的位置数据
    
    // TCP配置表操作
    bool saveTcpConfig(const TcpConfig &config);
    TcpConfig loadTcpConfig();
    bool clearTcpConfig();
    
    // 服务端配置表操作
    bool saveServerConfig(const ServerConfig &config);
    ServerConfig loadServerConfig();
    bool clearServerConfig();
    
    // 库区管理表操作
    bool saveWarehouseArea(const WarehouseArea &warehouse);
    QList<WarehouseArea> loadWarehouseAreas();
    bool updateWarehouseArea(const WarehouseArea &warehouse);
    bool deleteWarehouseArea(const QString &modelCode);
    bool clearWarehouseAreas();
    
    // 系统配置表操作（用于存储密码等系统设置）
    bool saveSystemConfig(const QString &key, const QString &value);
    QString loadSystemConfig(const QString &key, const QString &defaultValue = "");
    bool deleteSystemConfig(const QString &key);
    
    // AGT滑槽记录表操作
    bool saveAgtSlotRecord(const AgtSlotRecord &record);
    QList<AgtSlotRecord> loadAgtSlotRecords();
    QList<AgtSlotRecord> loadAgtSlotRecordsByTimeRange(const QDateTime &startTime, const QDateTime &endTime);
    bool deleteAgtSlotRecord(int recordId);
    bool clearAgtSlotRecords();
    
    // 总装记录表操作
    bool saveAssemblyRecord(const AssemblyRecord &record);
    QList<AssemblyRecord> loadAssemblyRecords();
    QList<AssemblyRecord> loadAssemblyRecordsByTimeRange(const QDateTime &startTime, const QDateTime &endTime);
    bool deleteAssemblyRecord(int recordId);
    bool clearAssemblyRecords();
    
    // 数据库维护
    bool backupDatabase(const QString &backupPath);
    bool restoreDatabase(const QString &backupPath);
    void closeDatabase();

private:
    QSqlDatabase m_database;
    DatabaseConfig m_config;  // MySQL连接配置
    
    // 辅助方法
    bool executeQuery(const QString &sql, const QVariantList &params = QVariantList());
    QString getLastError() const;
};

// 数据结构定义
struct TrayRecord {
    int id;
    QDateTime recordTime;
    QString lineName;
    QString position;
    QString trayType;
    QString modelType;
    QString operation;
    QString modelCode;
    int quantity;
    QString status;
    
    TrayRecord() : id(-1), quantity(0) {}
};

struct ModelInfo {
    int id;
    QString assemblyNumber;  // 装配编号
    QString code;
    QString name;
    int quantity;
    QString color;
    QDateTime createdAt;
    QDateTime updatedAt;
    
    ModelInfo() : id(-1), quantity(0) {}
};

struct PositionData {
    int id;
    int position;
    QString modelType;
    int quantity;
    QString color;
    bool isEmpty;
    QString status;  // 状态：正常/异常
    bool addEmptyTray;  // 是否空托盘+1（只有状态为异常时才能设置为true）
    QDateTime createdAt;
    QDateTime updatedAt;
    
    PositionData() : id(-1), position(-1), quantity(0), isEmpty(true), status("正常"), addEmptyTray(false) {}
};

struct TcpConfig {
    int id;
    QString serverHost;
    int serverPort;
    int heartbeatInterval;
    int reconnectInterval;
    bool autoReconnect;
    QDateTime lastConnected;
    QDateTime createdAt;
    QDateTime updatedAt;
    
    TcpConfig() : id(-1), serverPort(0), heartbeatInterval(0), reconnectInterval(0), autoReconnect(false) {}
};

struct ServerConfig {
    int id;
    QString serverHost;
    int serverPort;
    bool autoReconnect;
    int reconnectInterval;
    QDateTime createdAt;
    QDateTime updatedAt;
    
    ServerConfig() : id(-1), serverPort(0), autoReconnect(true), reconnectInterval(5000) {}
};

struct WarehouseArea {
    int id;
    QString modelCode;      // 车型代码
    QString modelName;      // 车型名称
    int maxStockPerUnit;    // 最大在库/台（4H）
    int minStockPerUnit;    // 最小在库/台（2.5H）
    int standardStockPerUnit; // 标准在库/台（3.5H）
    int alertStockPerUnit;  // 警戒在库/台（0.5H）
    int quantity;           // 数量
    int fullTrayCount;      // 实托盘数量（个）
    int emptyTrayCount;     // 空托盘数量（个）
    int edLineCount;        // ED线数量（个）
    int backupStockPerUnit; // 备用在库/台
    QDateTime createdAt;
    QDateTime updatedAt;
    
    WarehouseArea() : id(-1), maxStockPerUnit(0), minStockPerUnit(0), standardStockPerUnit(0), 
                     alertStockPerUnit(0), quantity(0), fullTrayCount(0), emptyTrayCount(0), edLineCount(0), backupStockPerUnit(0) {}
};

struct AgtSlotRecord {
    int id;
    int slotNumber;         // 滑槽号（1001, 1002, 1003, 1101, 1102, 1103）
    QString modelCode;      // 车型代码
    QString modelName;      // 车型名称
    QString status;         // 托盘进出状态
    QDateTime recordTime;    // 日期时间
    QDateTime createdAt;
    QDateTime updatedAt;
    
    AgtSlotRecord() : id(-1), slotNumber(0) {}
};

struct AssemblyRecord {
    int id;
    QString modelCode;      // 车型代码
    QString modelName;      // 车型名称
    QDateTime recordDateTime;  // 记录日期时间
    QDateTime createdAt;
    QDateTime updatedAt;
    
    AssemblyRecord() : id(-1) {}
};

#endif // DATABASE_H
