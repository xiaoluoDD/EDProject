#include "database.h"
#include "logger.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QSqlRecord>
#include <QStandardPaths>
#include <QDir>
#include <QDebug>
#include <QCoreApplication>
#include <QProcess>
#include <QFile>

Database::Database(QObject *parent)
    : QObject(parent)
{
    // MySQL连接配置已在DatabaseConfig结构体中设置默认值
    // 如果需要修改，可以在构造函数中重新设置
    qCInfo(logData) << "数据库配置 - 主机:" << m_config.hostName 
                     << "端口:" << m_config.port 
                     << "数据库:" << m_config.databaseName;
}

Database::~Database()
{
    closeDatabase();
}

bool Database::initialize()
{
    qCInfo(logData) << "初始化MySQL数据库";
    
    // 创建MySQL数据库连接
    m_database = QSqlDatabase::addDatabase("QMYSQL", "EDProjectDB");
    m_database.setHostName(m_config.hostName);
    m_database.setPort(m_config.port);
    m_database.setDatabaseName(m_config.databaseName);
    m_database.setUserName(m_config.userName);
    m_database.setPassword(m_config.password);
    
    // 不设置连接选项，使用默认连接方式（避免格式错误警告）
    // 如果出现SSL相关错误，会在下面的错误处理中重试
    
    if (!m_database.open()) {
        QString errorText = m_database.lastError().text();
        qCCritical(logData) << "无法连接MySQL数据库:" << errorText;
        
        // 如果检测到SSL相关错误，尝试不设置连接选项重新连接
        if (errorText.contains("SSL", Qt::CaseInsensitive) || 
            errorText.contains("certificate", Qt::CaseInsensitive) ||
            errorText.contains("Unable to get certificate", Qt::CaseInsensitive)) {
            qCInfo(logData) << "检测到SSL证书错误，尝试不使用SSL选项重新连接";
            
            // 关闭并移除当前连接
            if (m_database.isOpen()) {
                m_database.close();
            }
            QSqlDatabase::removeDatabase("EDProjectDB");
            
            // 重新创建连接，完全不设置连接选项
            m_database = QSqlDatabase::addDatabase("QMYSQL", "EDProjectDB");
            m_database.setHostName(m_config.hostName);
            m_database.setPort(m_config.port);
            m_database.setDatabaseName(m_config.databaseName);
            m_database.setUserName(m_config.userName);
            m_database.setPassword(m_config.password);
            // 不调用setConnectOptions，使用默认连接方式
            
            if (!m_database.open()) {
                qCCritical(logData) << "重试连接仍然失败:" << m_database.lastError().text();
                qCCritical(logData) << "请检查：1. MySQL服务是否运行 2. 数据库是否存在 3. 用户名密码是否正确";
                return false;
            }
            qCInfo(logData) << "不使用SSL选项连接成功";
        } else {
            qCCritical(logData) << "请检查：1. MySQL服务是否运行 2. 数据库是否存在 3. 用户名密码是否正确";
            return false;
        }
    }
    
    qCInfo(logData) << "MySQL数据库连接成功";
    
    // 设置字符集
    executeQuery("SET NAMES 'utf8mb4'");
    executeQuery("SET CHARACTER SET utf8mb4");
    
    // 创建表
    if (!createTables()) {
        qCCritical(logData) << "创建表失败";
        return false;
    }
    
    return true;
}

bool Database::isOpen() const
{
    return m_database.isOpen();
}

bool Database::createTables()
{
    qCInfo(logData) << "创建MySQL数据库表";
    
    // ED2数据记录表
    QString createED2TrayRecordsTable = R"(
        CREATE TABLE IF NOT EXISTS ed2_tray_records (
            id INT PRIMARY KEY AUTO_INCREMENT,
            record_time DATETIME NOT NULL,
            line_name VARCHAR(50) NOT NULL,
            position VARCHAR(50) NOT NULL,
            tray_type VARCHAR(50) NOT NULL,
            model_type VARCHAR(100) NOT NULL,
            operation VARCHAR(100) NOT NULL,
            model_code VARCHAR(50),
            quantity INT DEFAULT 0,
            status VARCHAR(50) DEFAULT '进入',
            created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
            INDEX idx_record_time (record_time),
            INDEX idx_line_name (line_name)
        ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci
    )";
    
    // ED3数据记录表
    QString createED3TrayRecordsTable = R"(
        CREATE TABLE IF NOT EXISTS ed3_tray_records (
            id INT PRIMARY KEY AUTO_INCREMENT,
            record_time DATETIME NOT NULL,
            line_name VARCHAR(50) NOT NULL,
            position VARCHAR(50) NOT NULL,
            tray_type VARCHAR(50) NOT NULL,
            model_type VARCHAR(100) NOT NULL,
            operation VARCHAR(100) NOT NULL,
            model_code VARCHAR(50),
            quantity INT DEFAULT 0,
            status VARCHAR(50) DEFAULT '进入',
            created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
            INDEX idx_record_time (record_time),
            INDEX idx_line_name (line_name)
        ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci
    )";
    
    // 车型管理表
    QString createModelInfosTable = R"(
        CREATE TABLE IF NOT EXISTS model_infos (
            id INT PRIMARY KEY AUTO_INCREMENT,
            assembly_number VARCHAR(50) DEFAULT '',
            code VARCHAR(50) UNIQUE NOT NULL,
            name VARCHAR(100) NOT NULL,
            quantity INT DEFAULT 0,
            color VARCHAR(20) DEFAULT '#4ECDC4',
            created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
            updated_at DATETIME DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
            INDEX idx_code (code)
        ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci
    )";
    
    // ED2可视化数据表
    QString createED2PositionDataTable = R"(
        CREATE TABLE IF NOT EXISTS ed2_position_data (
            id INT PRIMARY KEY AUTO_INCREMENT,
            position INT NOT NULL,
            model_type VARCHAR(100),
            quantity INT DEFAULT 0,
            color VARCHAR(20) DEFAULT '#4ECDC4',
            is_empty TINYINT(1) DEFAULT 1,
            status VARCHAR(50) DEFAULT '正常',
            add_empty_tray TINYINT(1) DEFAULT 0,
            created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
            updated_at DATETIME DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
            UNIQUE KEY uk_position (position)
        ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci
    )";
    
    // ED3可视化数据表
    QString createED3PositionDataTable = R"(
        CREATE TABLE IF NOT EXISTS ed3_position_data (
            id INT PRIMARY KEY AUTO_INCREMENT,
            position INT NOT NULL,
            model_type VARCHAR(100),
            quantity INT DEFAULT 0,
            color VARCHAR(20) DEFAULT '#4ECDC4',
            is_empty TINYINT(1) DEFAULT 1,
            status VARCHAR(50) DEFAULT '正常',
            add_empty_tray TINYINT(1) DEFAULT 0,
            created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
            updated_at DATETIME DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
            UNIQUE KEY uk_position (position)
        ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci
    )";
    
    // TCP配置表
    QString createTcpConfigTable = R"(
        CREATE TABLE IF NOT EXISTS tcp_config (
            id INT PRIMARY KEY AUTO_INCREMENT,
            server_host VARCHAR(100) DEFAULT 'localhost',
            server_port INT DEFAULT 8080,
            heartbeat_interval INT DEFAULT 30000,
            reconnect_interval INT DEFAULT 5000,
            auto_reconnect TINYINT(1) DEFAULT 1,
            last_connected DATETIME,
            created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
            updated_at DATETIME DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP
        ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci
    )";
    
    // 服务端配置表
    QString createServerConfigTable = R"(
        CREATE TABLE IF NOT EXISTS server_config (
            id INT PRIMARY KEY AUTO_INCREMENT,
            server_host VARCHAR(100) DEFAULT 'localhost',
            server_port INT DEFAULT 8080,
            reconnect_interval INT DEFAULT 5000,
            auto_reconnect TINYINT(1) DEFAULT 1,
            created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
            updated_at DATETIME DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP
        ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci
    )";
    
    // 库区管理表
    QString createWarehouseAreaTable = R"(
        CREATE TABLE IF NOT EXISTS warehouse_area (
            id INT PRIMARY KEY AUTO_INCREMENT,
            model_code VARCHAR(50) UNIQUE NOT NULL,
            model_name VARCHAR(100) NOT NULL,
            max_stock_per_unit INT DEFAULT 0,
            min_stock_per_unit INT DEFAULT 0,
            standard_stock_per_unit INT DEFAULT 0,
            alert_stock_per_unit INT DEFAULT 0,
            quantity INT DEFAULT 0,
            full_tray_count INT DEFAULT 0,
            empty_tray_count INT DEFAULT 0,
            ed_line_count INT DEFAULT 0,
            backup_stock_per_unit INT DEFAULT 0,
            created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
            updated_at DATETIME DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
            INDEX idx_model_code (model_code)
        ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci
    )";
    
    // 系统配置表（用于存储密码等系统设置）
    QString createSystemConfigTable = R"(
        CREATE TABLE IF NOT EXISTS system_config (
            id INT PRIMARY KEY AUTO_INCREMENT,
            config_key VARCHAR(100) UNIQUE NOT NULL,
            config_value VARCHAR(255),
            created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
            updated_at DATETIME DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
            INDEX idx_config_key (config_key)
        ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci
    )";
    
    // AGT滑槽记录表
    QString createAgtSlotRecordsTable = R"(
        CREATE TABLE IF NOT EXISTS agt_slot_records (
            id INT PRIMARY KEY AUTO_INCREMENT,
            slot_number INT NOT NULL DEFAULT 0,
            model_code VARCHAR(50) NOT NULL,
            model_name VARCHAR(100) NOT NULL,
            status VARCHAR(50) NOT NULL,
            record_time DATETIME NOT NULL,
            created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
            updated_at DATETIME DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
            INDEX idx_record_time (record_time),
            INDEX idx_model_code (model_code),
            INDEX idx_slot_number (slot_number)
        ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci
    )";
    
    // 总装记录表
    QString createAssemblyRecordsTable = R"(
        CREATE TABLE IF NOT EXISTS assembly_records (
            id INT PRIMARY KEY AUTO_INCREMENT,
            model_code VARCHAR(50) NOT NULL,
            model_name VARCHAR(100) NOT NULL,
            record_datetime DATETIME NOT NULL,
            created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
            updated_at DATETIME DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
            INDEX idx_model_code (model_code),
            INDEX idx_record_datetime (record_datetime)
        ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci
    )";
    
    // 执行创建表语句
    QStringList createStatements = {
        createED2TrayRecordsTable,
        createED3TrayRecordsTable,
        createModelInfosTable,
        createED2PositionDataTable,
        createED3PositionDataTable,
        createTcpConfigTable,
        createServerConfigTable,
        createWarehouseAreaTable,
        createSystemConfigTable,
        createAgtSlotRecordsTable,
        createAssemblyRecordsTable
    };
    
    for (const QString &sql : createStatements) {
        if (!executeQuery(sql)) {
            qCCritical(logData) << "创建表失败:" << sql;
            return false;
        }
    }
    
    // 为已存在的warehouse_area表添加新列（如果表已存在但缺少新列）
    // MySQL不支持IF NOT EXISTS，需要先检查列是否存在
    QSqlQuery checkQuery(m_database);
    
    // 检查 model_infos.assembly_number 列是否存在
    checkQuery.prepare("SHOW COLUMNS FROM model_infos LIKE 'assembly_number'");
    if (checkQuery.exec() && !checkQuery.next()) {
        if (executeQuery("ALTER TABLE model_infos ADD COLUMN assembly_number VARCHAR(50) DEFAULT '' AFTER id")) {
            qCInfo(logData) << "已为model_infos表添加assembly_number列";
        }
    }

    // 检查quantity列是否存在
    checkQuery.prepare("SHOW COLUMNS FROM warehouse_area LIKE 'quantity'");
    if (checkQuery.exec() && !checkQuery.next()) {
        // quantity列不存在，添加列
        if (executeQuery("ALTER TABLE warehouse_area ADD COLUMN quantity INT DEFAULT 0")) {
            qCInfo(logData) << "已为warehouse_area表添加quantity列";
        }
    }
    
    // 检查full_tray_count列是否存在
    checkQuery.prepare("SHOW COLUMNS FROM warehouse_area LIKE 'full_tray_count'");
    if (checkQuery.exec() && !checkQuery.next()) {
        // full_tray_count列不存在，添加列
        if (executeQuery("ALTER TABLE warehouse_area ADD COLUMN full_tray_count INT DEFAULT 0")) {
            qCInfo(logData) << "已为warehouse_area表添加full_tray_count列";
        }
    }
    
    // 检查empty_tray_count列是否存在
    checkQuery.prepare("SHOW COLUMNS FROM warehouse_area LIKE 'empty_tray_count'");
    if (checkQuery.exec() && !checkQuery.next()) {
        // empty_tray_count列不存在，添加列
        if (executeQuery("ALTER TABLE warehouse_area ADD COLUMN empty_tray_count INT DEFAULT 0")) {
            qCInfo(logData) << "已为warehouse_area表添加empty_tray_count列";
        }
    }
    
    // 检查max_stock_per_unit列是否存在
    checkQuery.prepare("SHOW COLUMNS FROM warehouse_area LIKE 'max_stock_per_unit'");
    if (checkQuery.exec() && !checkQuery.next()) {
        if (executeQuery("ALTER TABLE warehouse_area ADD COLUMN max_stock_per_unit INT DEFAULT 0")) {
            qCInfo(logData) << "已为warehouse_area表添加max_stock_per_unit列";
        }
    }
    
    // 检查min_stock_per_unit列是否存在
    checkQuery.prepare("SHOW COLUMNS FROM warehouse_area LIKE 'min_stock_per_unit'");
    if (checkQuery.exec() && !checkQuery.next()) {
        if (executeQuery("ALTER TABLE warehouse_area ADD COLUMN min_stock_per_unit INT DEFAULT 0")) {
            qCInfo(logData) << "已为warehouse_area表添加min_stock_per_unit列";
        }
    }
    
    // 检查standard_stock_per_unit列是否存在
    checkQuery.prepare("SHOW COLUMNS FROM warehouse_area LIKE 'standard_stock_per_unit'");
    if (checkQuery.exec() && !checkQuery.next()) {
        if (executeQuery("ALTER TABLE warehouse_area ADD COLUMN standard_stock_per_unit INT DEFAULT 0")) {
            qCInfo(logData) << "已为warehouse_area表添加standard_stock_per_unit列";
        }
    }
    
    // 检查backup_stock_per_unit列是否存在
    checkQuery.prepare("SHOW COLUMNS FROM warehouse_area LIKE 'backup_stock_per_unit'");
    if (checkQuery.exec() && !checkQuery.next()) {
        if (executeQuery("ALTER TABLE warehouse_area ADD COLUMN backup_stock_per_unit INT DEFAULT 0")) {
            qCInfo(logData) << "已为warehouse_area表添加backup_stock_per_unit列";
        }
    }
    
    // 检查alert_stock_per_unit列是否存在
    checkQuery.prepare("SHOW COLUMNS FROM warehouse_area LIKE 'alert_stock_per_unit'");
    if (checkQuery.exec() && !checkQuery.next()) {
        if (executeQuery("ALTER TABLE warehouse_area ADD COLUMN alert_stock_per_unit INT DEFAULT 0")) {
            qCInfo(logData) << "已为warehouse_area表添加alert_stock_per_unit列";
        }
    }
    
    // 检查ed_line_count列是否存在
    checkQuery.prepare("SHOW COLUMNS FROM warehouse_area LIKE 'ed_line_count'");
    if (checkQuery.exec() && !checkQuery.next()) {
        if (executeQuery("ALTER TABLE warehouse_area ADD COLUMN ed_line_count INT DEFAULT 0")) {
            qCInfo(logData) << "已为warehouse_area表添加ed_line_count列";
        }
    }
    
    // 检查agt_slot_records表的slot_number列是否存在
    checkQuery.prepare("SHOW COLUMNS FROM agt_slot_records LIKE 'slot_number'");
    if (checkQuery.exec() && !checkQuery.next()) {
        if (executeQuery("ALTER TABLE agt_slot_records ADD COLUMN slot_number INT NOT NULL DEFAULT 0")) {
            qCInfo(logData) << "已为agt_slot_records表添加slot_number列";
        }
    }
    
    // 检查server_config表的reconnect_interval列是否存在
    checkQuery.prepare("SHOW COLUMNS FROM server_config LIKE 'reconnect_interval'");
    if (checkQuery.exec() && !checkQuery.next()) {
        if (executeQuery("ALTER TABLE server_config ADD COLUMN reconnect_interval INT DEFAULT 5000")) {
            qCInfo(logData) << "已为server_config表添加reconnect_interval列";
        }
    }
    // 检查server_config表的auto_reconnect列是否存在
    checkQuery.prepare("SHOW COLUMNS FROM server_config LIKE 'auto_reconnect'");
    if (checkQuery.exec() && !checkQuery.next()) {
        if (executeQuery("ALTER TABLE server_config ADD COLUMN auto_reconnect TINYINT(1) DEFAULT 1")) {
            qCInfo(logData) << "已为server_config表添加auto_reconnect列";
        }
    }
    
    // 添加status字段（如果不存在）- 用于向后兼容
    QStringList alterStatements = {
        "ALTER TABLE ed2_position_data ADD COLUMN IF NOT EXISTS status VARCHAR(50) DEFAULT '正常'",
        "ALTER TABLE ed3_position_data ADD COLUMN IF NOT EXISTS status VARCHAR(50) DEFAULT '正常'"
    };
    
    // MySQL不支持IF NOT EXISTS，需要先检查字段是否存在
    for (const QString &tableName : QStringList() << "ed2_position_data" << "ed3_position_data") {
        QSqlQuery checkQuery(m_database);
        checkQuery.prepare(QString("SHOW COLUMNS FROM %1 LIKE 'status'").arg(tableName));
        if (checkQuery.exec() && !checkQuery.next()) {
            // 字段不存在，添加字段
            QString alterSql = QString("ALTER TABLE %1 ADD COLUMN status VARCHAR(50) DEFAULT '正常'").arg(tableName);
            if (!executeQuery(alterSql)) {
                qCWarning(logData) << QString("添加status字段失败: %1").arg(tableName);
            } else {
                qCInfo(logData) << QString("已为%1表添加status字段").arg(tableName);
            }
        }
    }
    
    // 检查并添加assembly_records表的record_datetime字段（如果不存在）
    QSqlQuery checkAssemblyQuery(m_database);
    checkAssemblyQuery.prepare("SHOW COLUMNS FROM assembly_records LIKE 'record_datetime'");
    if (checkAssemblyQuery.exec() && !checkAssemblyQuery.next()) {
        // record_datetime字段不存在，添加字段
        // 先添加允许NULL的字段，然后更新已有数据，最后设置为NOT NULL
        QString alterSql1 = "ALTER TABLE assembly_records ADD COLUMN record_datetime DATETIME NULL";
        if (executeQuery(alterSql1)) {
            // 更新已有数据，使用created_at作为默认值，如果没有则使用当前时间
            QString updateSql = "UPDATE assembly_records SET record_datetime = COALESCE(created_at, NOW()) WHERE record_datetime IS NULL";
            executeQuery(updateSql);
            
            // 设置为NOT NULL并添加默认值
            QString alterSql2 = "ALTER TABLE assembly_records MODIFY COLUMN record_datetime DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP";
            if (executeQuery(alterSql2)) {
                qCInfo(logData) << "已为assembly_records表添加record_datetime字段";
            } else {
                qCWarning(logData) << "设置record_datetime字段为NOT NULL失败: assembly_records";
            }
        } else {
            qCWarning(logData) << "添加record_datetime字段失败: assembly_records";
        }
    }
    
    // 检查并添加add_empty_tray字段到ed2_position_data和ed3_position_data表（如果不存在）
    qCInfo(logData) << "开始检查add_empty_tray字段";
    
    // 检查ed2_position_data表
    {
        QSqlQuery checkQuery(m_database);
        QString checkSql = "SHOW COLUMNS FROM ed2_position_data LIKE 'add_empty_tray'";
        if (checkQuery.exec(checkSql)) {
            if (!checkQuery.next()) {
                // 字段不存在，添加字段
                QString alterSql = "ALTER TABLE ed2_position_data ADD COLUMN add_empty_tray TINYINT(1) DEFAULT 0";
                if (executeQuery(alterSql)) {
                    qCInfo(logData) << "已为ed2_position_data表添加add_empty_tray字段";
                } else {
                    qCWarning(logData) << "添加add_empty_tray字段失败: ed2_position_data";
                }
            } else {
                qCInfo(logData) << "ed2_position_data表已存在add_empty_tray字段";
            }
        } else {
            qCWarning(logData) << "检查ed2_position_data表的add_empty_tray字段失败:" << checkQuery.lastError().text();
        }
        checkQuery.finish();
    }
    
    // 检查ed3_position_data表
    {
        QSqlQuery checkQuery(m_database);
        QString checkSql = "SHOW COLUMNS FROM ed3_position_data LIKE 'add_empty_tray'";
        if (checkQuery.exec(checkSql)) {
            if (!checkQuery.next()) {
                // 字段不存在，添加字段
                QString alterSql = "ALTER TABLE ed3_position_data ADD COLUMN add_empty_tray TINYINT(1) DEFAULT 0";
                if (executeQuery(alterSql)) {
                    qCInfo(logData) << "已为ed3_position_data表添加add_empty_tray字段";
                } else {
                    qCWarning(logData) << "添加add_empty_tray字段失败: ed3_position_data";
                }
            } else {
                qCInfo(logData) << "ed3_position_data表已存在add_empty_tray字段";
            }
        } else {
            qCWarning(logData) << "检查ed3_position_data表的add_empty_tray字段失败:" << checkQuery.lastError().text();
        }
        checkQuery.finish();
    }
    
    qCInfo(logData) << "所有MySQL表创建成功";
    return true;
}

bool Database::saveTrayRecord(const TrayRecord &record, const QString &lineName)
{
    // 根据lineName选择对应的表
    QString tableName = "ed2_tray_records";
    if (lineName.contains("ED3", Qt::CaseInsensitive)) {
        tableName = "ed3_tray_records";
    }
    
    QString sql = QString(R"(
        INSERT INTO %1 
        (record_time, line_name, position, tray_type, model_type, operation, model_code, quantity, status)
        VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)
    )").arg(tableName);
    
    QVariantList params = {
        record.recordTime.toString("yyyy-MM-dd HH:mm:ss"),  // 使用24小时制
        record.lineName,
        record.position,
        record.trayType,
        record.modelType,
        record.operation,
        record.modelCode,
        record.quantity,
        record.status
    };
    
    return executeQuery(sql, params);
}

bool Database::updateTrayRecord(int recordId, const TrayRecord &record, const QString &lineName)
{
    // 根据lineName选择对应的表
    QString tableName = "ed2_tray_records";
    if (lineName.contains("ED3", Qt::CaseInsensitive)) {
        tableName = "ed3_tray_records";
    }
    
    QString sql = QString(R"(
        UPDATE %1 
        SET record_time = ?, line_name = ?, position = ?, tray_type = ?, 
            model_type = ?, operation = ?, model_code = ?, quantity = ?, status = ?
        WHERE id = ?
    )").arg(tableName);
    
    QVariantList params = {
        record.recordTime.toString("yyyy-MM-dd HH:mm:ss"),  // 使用24小时制
        record.lineName,
        record.position,
        record.trayType,
        record.modelType,
        record.operation,
        record.modelCode,
        record.quantity,
        record.status,
        recordId
    };
    
    return executeQuery(sql, params);
}

bool Database::deleteTrayRecord(int recordId, const QString &lineName)
{
    // 根据lineName选择对应的表
    QString tableName = "ed2_tray_records";
    if (lineName.contains("ED3", Qt::CaseInsensitive)) {
        tableName = "ed3_tray_records";
    }
    
    QString sql = QString("DELETE FROM %1 WHERE id = ?").arg(tableName);
    QVariantList params = { recordId };
    
    return executeQuery(sql, params);
}

bool Database::deleteTrayRecordsBeforeDate(const QDateTime &date, const QString &lineName)
{
    // 根据lineName选择对应的表
    QString tableName = "ed2_tray_records";
    if (lineName.contains("ED3", Qt::CaseInsensitive)) {
        tableName = "ed3_tray_records";
    }
    
    // 删除指定日期之前的所有记录（不包括指定日期当天的记录）
    // 使用 DATE() 函数只比较日期部分，不比较时间
    QString sql = QString("DELETE FROM %1 WHERE DATE(record_time) < DATE(?)").arg(tableName);
    QVariantList params = { date.toString("yyyy-MM-dd HH:mm:ss") };
    
    QSqlQuery query(m_database);
    query.prepare(sql);
    
    for (int i = 0; i < params.size(); ++i) {
        query.bindValue(i, params[i]);
    }
    
    if (!query.exec()) {
        qCWarning(logData) << QString("删除%1日期之前的记录失败:").arg(lineName) << query.lastError().text();
        return false;
    }
    
    int deletedCount = query.numRowsAffected();
    qCInfo(logData) << QString("已删除%1条%2记录（日期 < %3）").arg(deletedCount).arg(lineName).arg(date.toString("yyyy-MM-dd"));
    
    return true;
}

QList<TrayRecord> Database::loadTrayRecords(const QString &lineName)
{
    QList<TrayRecord> records;
    
    // 根据lineName选择对应的表
    QString tableName = "ed2_tray_records";
    if (lineName.contains("ED3", Qt::CaseInsensitive)) {
        tableName = "ed3_tray_records";
    }
    
    QSqlQuery query(m_database);
    query.prepare(QString("SELECT * FROM %1 ORDER BY record_time DESC").arg(tableName));
    
    if (!query.exec()) {
        qCWarning(logData) << QString("加载%1数据记录失败:").arg(lineName) << query.lastError().text();
        return records;
    }
    
    while (query.next()) {
        TrayRecord record;
        record.id = query.value("id").toInt();
        
        // 尝试多种时间格式解析
        QDateTime dateTime;
        // 首先尝试从QVariant直接转换（MySQL DATETIME字段通常可以直接转换）
        dateTime = query.value("record_time").toDateTime();
        if (!dateTime.isValid()) {
            // 如果直接转换失败，尝试字符串解析
            QString timeStr = query.value("record_time").toString();
            // 尝试24小时制格式
            dateTime = QDateTime::fromString(timeStr, "yyyy-MM-dd HH:mm:ss");
            if (!dateTime.isValid()) {
                // 尝试12小时制格式
                dateTime = QDateTime::fromString(timeStr, "yyyy-MM-dd hh:mm:ss");
            }
            if (!dateTime.isValid()) {
                // 尝试MySQL标准格式（可能包含T分隔符）
                dateTime = QDateTime::fromString(timeStr, "yyyy-MM-ddTHH:mm:ss");
            }
            if (!dateTime.isValid()) {
                // 如果还是无效，使用当前时间
                qCWarning(logData) << QString("无法解析时间字符串: %1，使用当前时间").arg(timeStr);
                dateTime = QDateTime::currentDateTime();
            }
        }
        record.recordTime = dateTime;
        
        record.lineName = query.value("line_name").toString();
        record.position = query.value("position").toString();
        record.trayType = query.value("tray_type").toString();
        record.modelType = query.value("model_type").toString();
        record.operation = query.value("operation").toString();
        record.modelCode = query.value("model_code").toString();
        record.quantity = query.value("quantity").toInt();
        record.status = query.value("status").toString();
        
        records.append(record);
    }
    
    return records;
}

QList<TrayRecord> Database::loadTrayRecordsByTimeRange(const QDateTime &startTime, const QDateTime &endTime, const QString &lineName)
{
    QList<TrayRecord> records;
    
    // 根据lineName选择对应的表
    QString tableName = "ed2_tray_records";
    if (lineName.contains("ED3", Qt::CaseInsensitive)) {
        tableName = "ed3_tray_records";
    }
    
    QString sql = QString("SELECT * FROM %1 WHERE record_time >= ? AND record_time <= ? ORDER BY record_time DESC").arg(tableName);
    
    QSqlQuery query(m_database);
    query.prepare(sql);
    query.bindValue(0, startTime);
    query.bindValue(1, endTime);
    
    if (!query.exec()) {
        qCWarning(logData) << QString("按时间范围加载%1数据记录失败:").arg(lineName) << query.lastError().text();
        return records;
    }
    
    while (query.next()) {
        TrayRecord record;
        record.id = query.value("id").toInt();
        
        // 尝试多种时间格式解析
        QDateTime dateTime;
        // 首先尝试从QVariant直接转换（MySQL DATETIME字段通常可以直接转换）
        dateTime = query.value("record_time").toDateTime();
        if (!dateTime.isValid()) {
            // 如果直接转换失败，尝试字符串解析
            QString timeStr = query.value("record_time").toString();
            // 尝试24小时制格式
            dateTime = QDateTime::fromString(timeStr, "yyyy-MM-dd HH:mm:ss");
            if (!dateTime.isValid()) {
                // 尝试12小时制格式
                dateTime = QDateTime::fromString(timeStr, "yyyy-MM-dd hh:mm:ss");
            }
            if (!dateTime.isValid()) {
                // 尝试MySQL标准格式（可能包含T分隔符）
                dateTime = QDateTime::fromString(timeStr, "yyyy-MM-ddTHH:mm:ss");
            }
            if (!dateTime.isValid()) {
                // 如果还是无效，使用当前时间
                qCWarning(logData) << QString("无法解析时间字符串: %1，使用当前时间").arg(timeStr);
                dateTime = QDateTime::currentDateTime();
            }
        }
        record.recordTime = dateTime;
        
        record.lineName = query.value("line_name").toString();
        record.position = query.value("position").toString();
        record.trayType = query.value("tray_type").toString();
        record.modelType = query.value("model_type").toString();
        record.operation = query.value("operation").toString();
        record.modelCode = query.value("model_code").toString();
        record.quantity = query.value("quantity").toInt();
        record.status = query.value("status").toString();
        
        records.append(record);
    }
    
    qCInfo(logData) << QString("加载了%1的%2条数据记录").arg(lineName).arg(records.size());
    return records;
}

bool Database::clearTrayRecords(const QString &lineName)
{
    // 根据lineName选择对应的表
    QString tableName = "ed2_tray_records";
    if (lineName.contains("ED3", Qt::CaseInsensitive)) {
        tableName = "ed3_tray_records";
    }
    
    return executeQuery(QString("DELETE FROM %1").arg(tableName));
}

bool Database::saveModelInfo(const ModelInfo &model)
{
    QString sql = R"(
        INSERT INTO model_infos 
        (assembly_number, code, name, quantity, color, updated_at)
        VALUES (?, ?, ?, ?, ?, NOW())
        ON DUPLICATE KEY UPDATE
            assembly_number = VALUES(assembly_number),
            name = VALUES(name),
            quantity = VALUES(quantity),
            color = VALUES(color),
            updated_at = NOW()
    )";
    
    QVariantList params = {
        model.assemblyNumber,
        model.code,
        model.name,
        model.quantity,
        model.color
    };
    
    return executeQuery(sql, params);
}

QList<ModelInfo> Database::loadModelInfos()
{
    QList<ModelInfo> models;
    
    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM model_infos ORDER BY code");
    
    if (!query.exec()) {
        qCWarning(logData) << "加载车型信息失败:" << query.lastError().text();
        return models;
    }
    
    while (query.next()) {
        ModelInfo model;
        model.id = query.value("id").toInt();
        if (query.record().indexOf("assembly_number") >= 0) {
            model.assemblyNumber = query.value("assembly_number").toString();
        }
        model.code = query.value("code").toString();
        model.name = query.value("name").toString();
        model.quantity = query.value("quantity").toInt();
        model.color = query.value("color").toString();
        model.createdAt = QDateTime::fromString(query.value("created_at").toString(), "yyyy-MM-dd hh:mm:ss");
        model.updatedAt = QDateTime::fromString(query.value("updated_at").toString(), "yyyy-MM-dd hh:mm:ss");
        
        models.append(model);
    }
    
    qCInfo(logData) << "加载了" << models.size() << "个车型信息";
    return models;
}

bool Database::updateModelInfo(const ModelInfo &model)
{
    QString sql = R"(
        UPDATE model_infos 
        SET assembly_number = ?, name = ?, quantity = ?, color = ?, updated_at = CURRENT_TIMESTAMP
        WHERE code = ?
    )";
    
    QVariantList params = {
        model.assemblyNumber,
        model.name,
        model.quantity,
        model.color,
        model.code
    };
    
    return executeQuery(sql, params);
}

bool Database::deleteModelInfo(const QString &code)
{
    QString sql = "DELETE FROM model_infos WHERE code = ?";
    QVariantList params = { code };
    
    return executeQuery(sql, params);
}

bool Database::clearModelInfos()
{
    return executeQuery("DELETE FROM model_infos");
}

bool Database::savePositionData(const PositionData &data, int position, const QString &lineName)
{
    // 根据lineName选择对应的表
    QString tableName = "ed2_position_data";
    if (lineName.contains("ED3", Qt::CaseInsensitive)) {
        tableName = "ed3_position_data";
    }
    
    QString sql = QString(R"(
        INSERT INTO %1 
        (position, model_type, quantity, color, is_empty, status, add_empty_tray, updated_at)
        VALUES (?, ?, ?, ?, ?, ?, ?, NOW())
        ON DUPLICATE KEY UPDATE
            model_type = VALUES(model_type),
            quantity = VALUES(quantity),
            color = VALUES(color),
            is_empty = VALUES(is_empty),
            status = VALUES(status),
            add_empty_tray = VALUES(add_empty_tray),
            updated_at = NOW()
    )").arg(tableName);
    
    QVariantList params = {
        position,
        data.modelType,
        data.quantity,
        data.color,
        data.isEmpty ? 1 : 0,  // MySQL需要明确的0/1值
        data.status.isEmpty() ? "正常" : data.status,
        data.addEmptyTray ? 1 : 0  // MySQL需要明确的0/1值
    };
    
    return executeQuery(sql, params);
}

QList<PositionData> Database::loadPositionData(const QString &lineName)
{
    QList<PositionData> positions;
    
    // 根据lineName选择对应的表
    QString tableName = "ed2_position_data";
    if (lineName.contains("ED3", Qt::CaseInsensitive)) {
        tableName = "ed3_position_data";
    }
    
    QSqlQuery query(m_database);
    query.prepare(QString("SELECT * FROM %1 ORDER BY position").arg(tableName));
    
    if (!query.exec()) {
        qCWarning(logData) << QString("加载%1位置数据失败:").arg(lineName) << query.lastError().text();
        return positions;
    }
    
    while (query.next()) {
        PositionData data;
        data.id = query.value("id").toInt();
        data.position = query.value("position").toInt();
        data.modelType = query.value("model_type").toString();
        data.quantity = query.value("quantity").toInt();
        data.color = query.value("color").toString();
        data.isEmpty = query.value("is_empty").toBool();
        // 如果status字段不存在（旧数据），默认为"正常"
        if (query.record().indexOf("status") >= 0) {
            data.status = query.value("status").toString();
            if (data.status.isEmpty()) {
                data.status = "正常";
            }
        } else {
            data.status = "正常";
        }
        // 如果add_empty_tray字段不存在（旧数据），默认为false
        if (query.record().indexOf("add_empty_tray") >= 0) {
            data.addEmptyTray = query.value("add_empty_tray").toBool();
        } else {
            data.addEmptyTray = false;
        }
        data.createdAt = QDateTime::fromString(query.value("created_at").toString(), "yyyy-MM-dd hh:mm:ss");
        data.updatedAt = QDateTime::fromString(query.value("updated_at").toString(), "yyyy-MM-dd hh:mm:ss");
        
        positions.append(data);
    }
    
    qCInfo(logData) << QString("加载了%1的%2个位置数据").arg(lineName).arg(positions.size());
    return positions;
}

bool Database::clearPositionData(const QString &lineName)
{
    // 根据lineName选择对应的表
    QString tableName = "ed2_position_data";
    if (lineName.contains("ED3", Qt::CaseInsensitive)) {
        tableName = "ed3_position_data";
    }
    
    return executeQuery(QString("DELETE FROM %1").arg(tableName));
}

bool Database::deletePositionData(int position, const QString &lineName)
{
    // 根据lineName选择对应的表
    QString tableName = "ed2_position_data";
    if (lineName.contains("ED3", Qt::CaseInsensitive)) {
        tableName = "ed3_position_data";
    }
    
    QString sql = QString("DELETE FROM %1 WHERE position = ?").arg(tableName);
    QVariantList params = { position };
    
    return executeQuery(sql, params);
}

bool Database::clearPositionDataRange(int minPosition, int maxPosition, const QString &lineName)
{
    // 根据lineName选择对应的表
    QString tableName = "ed2_position_data";
    if (lineName.contains("ED3", Qt::CaseInsensitive)) {
        tableName = "ed3_position_data";
    }
    
    QString sql = QString("DELETE FROM %1 WHERE position >= ? AND position < ?").arg(tableName);
    QVariantList params = { minPosition, maxPosition };
    return executeQuery(sql, params);
}

bool Database::saveTcpConfig(const TcpConfig &config)
{
    QString sql = R"(
        INSERT INTO tcp_config 
        (id, server_host, server_port, heartbeat_interval, reconnect_interval, auto_reconnect, last_connected, updated_at)
        VALUES (1, ?, ?, ?, ?, ?, ?, NOW())
        ON DUPLICATE KEY UPDATE
            server_host = VALUES(server_host),
            server_port = VALUES(server_port),
            heartbeat_interval = VALUES(heartbeat_interval),
            reconnect_interval = VALUES(reconnect_interval),
            auto_reconnect = VALUES(auto_reconnect),
            last_connected = VALUES(last_connected),
            updated_at = NOW()
    )";
    
    QVariantList params = {
        config.serverHost,
        config.serverPort,
        config.heartbeatInterval,
        config.reconnectInterval,
        config.autoReconnect ? 1 : 0,  // MySQL需要明确的0/1值
        config.lastConnected.toString("yyyy-MM-dd hh:mm:ss")
    };
    
    return executeQuery(sql, params);
}

TcpConfig Database::loadTcpConfig()
{
    TcpConfig config;
    
    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM tcp_config WHERE id = 1");
    
    if (!query.exec() || !query.next()) {
        qCWarning(logData) << "加载TCP配置失败，使用默认配置";
        return config;
    }
    
    config.id = query.value("id").toInt();
    config.serverHost = query.value("server_host").toString();
    config.serverPort = query.value("server_port").toInt();
    config.heartbeatInterval = query.value("heartbeat_interval").toInt();
    config.reconnectInterval = query.value("reconnect_interval").toInt();
    config.autoReconnect = query.value("auto_reconnect").toBool();
    config.lastConnected = QDateTime::fromString(query.value("last_connected").toString(), "yyyy-MM-dd hh:mm:ss");
    config.createdAt = QDateTime::fromString(query.value("created_at").toString(), "yyyy-MM-dd hh:mm:ss");
    config.updatedAt = QDateTime::fromString(query.value("updated_at").toString(), "yyyy-MM-dd hh:mm:ss");
    
    qCInfo(logData) << "TCP配置加载成功";
    return config;
}

bool Database::clearTcpConfig()
{
    return executeQuery("DELETE FROM tcp_config");
}

bool Database::backupDatabase(const QString &backupPath)
{
    qCInfo(logData) << "备份MySQL数据库到:" << backupPath;
    
    // MySQL备份需要使用mysqldump命令
    QString mysqldumpCmd = "mysqldump";
    QStringList arguments;
    arguments << "-h" << m_config.hostName
              << "-P" << QString::number(m_config.port)
              << "-u" << m_config.userName
              << QString("-p%1").arg(m_config.password)  // -p和密码之间不能有空格
              << "--single-transaction"
              << "--routines"
              << "--triggers"
              << m_config.databaseName;
    
    QProcess process;
    process.setStandardOutputFile(backupPath);
    process.start(mysqldumpCmd, arguments);
    
    if (!process.waitForFinished(30000)) {  // 30秒超时
        qCWarning(logData) << "数据库备份超时";
        return false;
    }
    
    if (process.exitCode() == 0) {
        qCInfo(logData) << "MySQL数据库备份成功";
        return true;
    } else {
        qCWarning(logData) << "数据库备份失败，错误码:" << process.exitCode();
        qCWarning(logData) << "错误信息:" << QString::fromLocal8Bit(process.readAllStandardError());
        return false;
    }
}

bool Database::restoreDatabase(const QString &backupPath)
{
    qCInfo(logData) << "从备份恢复MySQL数据库:" << backupPath;
    
    if (!QFile::exists(backupPath)) {
        qCWarning(logData) << "备份文件不存在:" << backupPath;
        return false;
    }
    
    // MySQL恢复需要使用mysql命令
    QString mysqlCmd = "mysql";
    QStringList arguments;
    arguments << "-h" << m_config.hostName
              << "-P" << QString::number(m_config.port)
              << "-u" << m_config.userName
              << QString("-p%1").arg(m_config.password)  // -p和密码之间不能有空格
              << m_config.databaseName;
    
    QProcess process;
    process.setStandardInputFile(backupPath);
    process.start(mysqlCmd, arguments);
    
    if (!process.waitForFinished(60000)) {  // 60秒超时
        qCWarning(logData) << "数据库恢复超时";
        return false;
    }
    
    if (process.exitCode() == 0) {
        qCInfo(logData) << "MySQL数据库恢复成功";
        return true;
    } else {
        qCWarning(logData) << "数据库恢复失败，错误码:" << process.exitCode();
        qCWarning(logData) << "错误信息:" << QString::fromLocal8Bit(process.readAllStandardError());
        return false;
    }
}

void Database::closeDatabase()
{
    if (m_database.isOpen()) {
        m_database.close();
        qCInfo(logData) << "数据库连接已关闭";
    }
}

bool Database::executeQuery(const QString &sql, const QVariantList &params)
{
    QSqlQuery query(m_database);
    query.prepare(sql);
    
    for (const QVariant &param : params) {
        query.addBindValue(param);
    }
    
    if (!query.exec()) {
        qCWarning(logData) << "SQL执行失败:" << query.lastError().text();
        qCWarning(logData) << "SQL语句:" << sql;
        return false;
    }
    
    return true;
}

QString Database::getLastError() const
{
    return m_database.lastError().text();
}

// 库区管理表操作实现
bool Database::saveWarehouseArea(const WarehouseArea &warehouse)
{
    QString sql = R"(
        INSERT INTO warehouse_area 
        (model_code, model_name, max_stock_per_unit, min_stock_per_unit, standard_stock_per_unit, alert_stock_per_unit,
         quantity, full_tray_count, empty_tray_count, ed_line_count, backup_stock_per_unit, updated_at)
        VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, NOW())
        ON DUPLICATE KEY UPDATE
            model_name = VALUES(model_name),
            max_stock_per_unit = VALUES(max_stock_per_unit),
            min_stock_per_unit = VALUES(min_stock_per_unit),
            standard_stock_per_unit = VALUES(standard_stock_per_unit),
            alert_stock_per_unit = VALUES(alert_stock_per_unit),
            quantity = VALUES(quantity),
            full_tray_count = VALUES(full_tray_count),
            empty_tray_count = VALUES(empty_tray_count),
            ed_line_count = VALUES(ed_line_count),
            backup_stock_per_unit = VALUES(backup_stock_per_unit),
            updated_at = NOW()
    )";
    
    QVariantList params = {
        warehouse.modelCode,
        warehouse.modelName,
        warehouse.maxStockPerUnit,
        warehouse.minStockPerUnit,
        warehouse.standardStockPerUnit,
        warehouse.alertStockPerUnit,
        warehouse.quantity,
        warehouse.fullTrayCount,
        warehouse.emptyTrayCount,
        warehouse.edLineCount,
        warehouse.backupStockPerUnit
    };
    
    return executeQuery(sql, params);
}

QList<WarehouseArea> Database::loadWarehouseAreas()
{
    QList<WarehouseArea> warehouses;
    
    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM warehouse_area ORDER BY model_code");
    
    if (!query.exec()) {
        qCWarning(logData) << "加载库区数据失败:" << query.lastError().text();
        return warehouses;
    }
    
    while (query.next()) {
        WarehouseArea warehouse;
        warehouse.id = query.value("id").toInt();
        warehouse.modelCode = query.value("model_code").toString();
        warehouse.modelName = query.value("model_name").toString();
        // 兼容旧数据：如果新列不存在，默认为0
        if (query.record().indexOf("max_stock_per_unit") >= 0) {
            warehouse.maxStockPerUnit = query.value("max_stock_per_unit").toInt();
        } else {
            warehouse.maxStockPerUnit = 0;
        }
        if (query.record().indexOf("min_stock_per_unit") >= 0) {
            warehouse.minStockPerUnit = query.value("min_stock_per_unit").toInt();
        } else {
            warehouse.minStockPerUnit = 0;
        }
        if (query.record().indexOf("standard_stock_per_unit") >= 0) {
            warehouse.standardStockPerUnit = query.value("standard_stock_per_unit").toInt();
        } else {
            warehouse.standardStockPerUnit = 0;
        }
        if (query.record().indexOf("alert_stock_per_unit") >= 0) {
            warehouse.alertStockPerUnit = query.value("alert_stock_per_unit").toInt();
        } else {
            warehouse.alertStockPerUnit = 0;
        }
        if (query.record().indexOf("quantity") >= 0) {
            warehouse.quantity = query.value("quantity").toInt();
        } else {
            warehouse.quantity = 0;
        }
        if (query.record().indexOf("full_tray_count") >= 0) {
            warehouse.fullTrayCount = query.value("full_tray_count").toInt();
        } else {
            warehouse.fullTrayCount = 0;
        }
        if (query.record().indexOf("empty_tray_count") >= 0) {
            warehouse.emptyTrayCount = query.value("empty_tray_count").toInt();
        } else {
            warehouse.emptyTrayCount = 0;
        }
        if (query.record().indexOf("ed_line_count") >= 0) {
            warehouse.edLineCount = query.value("ed_line_count").toInt();
        } else {
            warehouse.edLineCount = 0;
        }
        if (query.record().indexOf("backup_stock_per_unit") >= 0) {
            warehouse.backupStockPerUnit = query.value("backup_stock_per_unit").toInt();
        } else {
            warehouse.backupStockPerUnit = 0;
        }
        warehouse.createdAt = QDateTime::fromString(query.value("created_at").toString(), "yyyy-MM-dd hh:mm:ss");
        warehouse.updatedAt = QDateTime::fromString(query.value("updated_at").toString(), "yyyy-MM-dd hh:mm:ss");
        
        warehouses.append(warehouse);
    }
    
    qCInfo(logData) << "加载了" << warehouses.size() << "条库区数据";
    return warehouses;
}

bool Database::updateWarehouseArea(const WarehouseArea &warehouse)
{
    QString sql = R"(
        UPDATE warehouse_area 
        SET model_name = ?, max_stock_per_unit = ?, min_stock_per_unit = ?, standard_stock_per_unit = ?,
            quantity = ?, full_tray_count = ?, empty_tray_count = ?, ed_line_count = ?, backup_stock_per_unit = ?, 
            updated_at = CURRENT_TIMESTAMP
        WHERE model_code = ?
    )";
    
    QVariantList params = {
        warehouse.modelName,
        warehouse.maxStockPerUnit,
        warehouse.minStockPerUnit,
        warehouse.standardStockPerUnit,
        warehouse.quantity,
        warehouse.fullTrayCount,
        warehouse.emptyTrayCount,
        warehouse.edLineCount,
        warehouse.backupStockPerUnit,
        warehouse.modelCode
    };
    
    return executeQuery(sql, params);
}

bool Database::deleteWarehouseArea(const QString &modelCode)
{
    QString sql = "DELETE FROM warehouse_area WHERE model_code = ?";
    QVariantList params = { modelCode };
    
    return executeQuery(sql, params);
}

bool Database::clearWarehouseAreas()
{
    return executeQuery("DELETE FROM warehouse_area");
}

// 系统配置表操作
bool Database::saveSystemConfig(const QString &key, const QString &value)
{
    QString sql = R"(
        INSERT INTO system_config (config_key, config_value)
        VALUES (?, ?)
        ON DUPLICATE KEY UPDATE config_value = ?, updated_at = CURRENT_TIMESTAMP
    )";
    
    QVariantList params = { key, value, value };
    
    return executeQuery(sql, params);
}

QString Database::loadSystemConfig(const QString &key, const QString &defaultValue)
{
    // 检查数据库是否打开
    if (!m_database.isOpen()) {
        qCDebug(logData) << QString("数据库未打开，返回默认配置值: %1").arg(key);
        return defaultValue;
    }
    
    QString sql = "SELECT config_value FROM system_config WHERE config_key = ?";
    QVariantList params = { key };
    
    QSqlQuery query(m_database);
    query.prepare(sql);
    
    for (int i = 0; i < params.size(); ++i) {
        query.bindValue(i, params[i]);
    }
    
    if (!query.exec()) {
        qCWarning(logData) << "加载系统配置失败:" << query.lastError().text();
        return defaultValue;
    }
    
    if (query.next()) {
        return query.value(0).toString();
    }
    
    return defaultValue;
}

void Database::setConfig(const DatabaseConfig &config)
{
    m_config = config;
    qCInfo(logData) << QString("数据库配置已更新 - 主机:%1, 端口:%2, 数据库:%3, 用户:%4")
                    .arg(m_config.hostName).arg(m_config.port).arg(m_config.databaseName).arg(m_config.userName);
}

DatabaseConfig Database::getConfig() const
{
    return m_config;
}

bool Database::deleteSystemConfig(const QString &key)
{
    QString sql = "DELETE FROM system_config WHERE config_key = ?";
    QVariantList params = { key };
    
    return executeQuery(sql, params);
}

// AGT滑槽记录表操作
bool Database::saveAgtSlotRecord(const AgtSlotRecord &record)
{
    QString sql;
    QVariantList params;
    
    if (record.id > 0) {
        // 更新现有记录
        sql = R"(
            UPDATE agt_slot_records
            SET slot_number = ?, model_code = ?, model_name = ?, status = ?, record_time = ?, updated_at = CURRENT_TIMESTAMP
            WHERE id = ?
        )";
        params = {
            record.slotNumber,
            record.modelCode,
            record.modelName,
            record.status,
            record.recordTime,
            record.id
        };
    } else {
        // 插入新记录
        sql = R"(
            INSERT INTO agt_slot_records (slot_number, model_code, model_name, status, record_time)
            VALUES (?, ?, ?, ?, ?)
        )";
        params = {
            record.slotNumber,
            record.modelCode,
            record.modelName,
            record.status,
            record.recordTime
        };
    }
    
    return executeQuery(sql, params);
}

QList<AgtSlotRecord> Database::loadAgtSlotRecords()
{
    QList<AgtSlotRecord> records;
    
    QString sql = "SELECT id, slot_number, model_code, model_name, status, record_time, created_at, updated_at FROM agt_slot_records ORDER BY record_time ASC";
    
    QSqlQuery query(m_database);
    if (!query.exec(sql)) {
        qCWarning(logData) << "加载AGT滑槽记录失败:" << query.lastError().text();
        return records;
    }
    
    while (query.next()) {
        AgtSlotRecord record;
        record.id = query.value(0).toInt();
        record.slotNumber = query.value(1).toInt();
        record.modelCode = query.value(2).toString();
        record.modelName = query.value(3).toString();
        record.status = query.value(4).toString();
        record.recordTime = query.value(5).toDateTime();
        record.createdAt = query.value(6).toDateTime();
        record.updatedAt = query.value(7).toDateTime();
        
        records.append(record);
    }
    
    return records;
}

QList<AgtSlotRecord> Database::loadAgtSlotRecordsByTimeRange(const QDateTime &startTime, const QDateTime &endTime)
{
    QList<AgtSlotRecord> records;
    
    QString sql = "SELECT id, slot_number, model_code, model_name, status, record_time, created_at, updated_at FROM agt_slot_records WHERE record_time >= ? AND record_time <= ? ORDER BY record_time ASC";
    
    QSqlQuery query(m_database);
    query.prepare(sql);
    query.bindValue(0, startTime);
    query.bindValue(1, endTime);
    
    if (!query.exec()) {
        qCWarning(logData) << "按时间范围加载AGT滑槽记录失败:" << query.lastError().text();
        return records;
    }
    
    while (query.next()) {
        AgtSlotRecord record;
        record.id = query.value(0).toInt();
        record.slotNumber = query.value(1).toInt();
        record.modelCode = query.value(2).toString();
        record.modelName = query.value(3).toString();
        record.status = query.value(4).toString();
        record.recordTime = query.value(5).toDateTime();
        record.createdAt = query.value(6).toDateTime();
        record.updatedAt = query.value(7).toDateTime();
        
        records.append(record);
    }
    
    return records;
}

bool Database::deleteAgtSlotRecord(int recordId)
{
    QString sql = "DELETE FROM agt_slot_records WHERE id = ?";
    QVariantList params = { recordId };
    
    return executeQuery(sql, params);
}

bool Database::clearAgtSlotRecords()
{
    return executeQuery("DELETE FROM agt_slot_records");
}

// 总装记录表操作
bool Database::saveAssemblyRecord(const AssemblyRecord &record)
{
    QString sql;
    QVariantList params;
    
    if (record.id > 0) {
        // 更新现有记录
        sql = R"(
            UPDATE assembly_records
            SET model_code = ?, model_name = ?, record_datetime = ?, updated_at = CURRENT_TIMESTAMP
            WHERE id = ?
        )";
        params = {
            record.modelCode,
            record.modelName,
            record.recordDateTime,
            record.id
        };
    } else {
        // 插入新记录
        sql = R"(
            INSERT INTO assembly_records (model_code, model_name, record_datetime)
            VALUES (?, ?, ?)
        )";
        params = {
            record.modelCode,
            record.modelName,
            record.recordDateTime
        };
    }
    
    return executeQuery(sql, params);
}

QList<AssemblyRecord> Database::loadAssemblyRecords()
{
    QList<AssemblyRecord> records;
    
    QString sql = "SELECT id, model_code, model_name, record_datetime, created_at, updated_at FROM assembly_records ORDER BY record_datetime DESC";
    
    QSqlQuery query(m_database);
    if (!query.exec(sql)) {
        qCWarning(logData) << "加载总装记录失败:" << query.lastError().text();
        return records;
    }
    
    while (query.next()) {
        AssemblyRecord record;
        record.id = query.value(0).toInt();
        record.modelCode = query.value(1).toString();
        record.modelName = query.value(2).toString();
        record.recordDateTime = query.value(3).toDateTime();
        record.createdAt = query.value(4).toDateTime();
        record.updatedAt = query.value(5).toDateTime();
        
        records.append(record);
    }
    
    return records;
}

QList<AssemblyRecord> Database::loadAssemblyRecordsByTimeRange(const QDateTime &startTime, const QDateTime &endTime)
{
    QList<AssemblyRecord> records;
    
    QString sql = "SELECT id, model_code, model_name, record_datetime, created_at, updated_at FROM assembly_records WHERE record_datetime >= ? AND record_datetime <= ? ORDER BY record_datetime DESC";
    
    QSqlQuery query(m_database);
    query.prepare(sql);
    query.bindValue(0, startTime);
    query.bindValue(1, endTime);
    
    if (!query.exec()) {
        qCWarning(logData) << "按时间范围加载总装记录失败:" << query.lastError().text();
        return records;
    }
    
    while (query.next()) {
        AssemblyRecord record;
        record.id = query.value(0).toInt();
        record.modelCode = query.value(1).toString();
        record.modelName = query.value(2).toString();
        record.recordDateTime = query.value(3).toDateTime();
        record.createdAt = query.value(4).toDateTime();
        record.updatedAt = query.value(5).toDateTime();
        
        records.append(record);
    }
    
    return records;
}

bool Database::deleteAssemblyRecord(int recordId)
{
    QString sql = "DELETE FROM assembly_records WHERE id = ?";
    QVariantList params = { recordId };
    
    return executeQuery(sql, params);
}

bool Database::clearAssemblyRecords()
{
    return executeQuery("DELETE FROM assembly_records");
}

// 服务端配置表操作
bool Database::saveServerConfig(const ServerConfig &config)
{
    QString sql = R"(
        INSERT INTO server_config 
        (id, server_host, server_port, reconnect_interval, auto_reconnect, updated_at)
        VALUES (1, ?, ?, ?, ?, NOW())
        ON DUPLICATE KEY UPDATE
            server_host = VALUES(server_host),
            server_port = VALUES(server_port),
            reconnect_interval = VALUES(reconnect_interval),
            auto_reconnect = VALUES(auto_reconnect),
            updated_at = NOW()
    )";
    
    QVariantList params = {
        config.serverHost,
        config.serverPort,
        config.reconnectInterval > 0 ? config.reconnectInterval : 5000,
        config.autoReconnect ? 1 : 0
    };
    
    return executeQuery(sql, params);
}

ServerConfig Database::loadServerConfig()
{
    ServerConfig config;
    
    QSqlQuery query(m_database);
    query.prepare("SELECT * FROM server_config WHERE id = 1");
    
    if (!query.exec() || !query.next()) {
        qCWarning(logData) << "加载服务端配置失败，使用默认配置";
        return config;
    }
    
    config.id = query.value("id").toInt();
    config.serverHost = query.value("server_host").toString();
    config.serverPort = query.value("server_port").toInt();
    if (query.record().indexOf("reconnect_interval") >= 0) {
        int ri = query.value("reconnect_interval").toInt();
        config.reconnectInterval = (ri > 0) ? ri : 5000;
    }
    if (query.record().indexOf("auto_reconnect") >= 0) {
        config.autoReconnect = query.value("auto_reconnect").toBool();
    }
    config.createdAt = QDateTime::fromString(query.value("created_at").toString(), "yyyy-MM-dd hh:mm:ss");
    config.updatedAt = QDateTime::fromString(query.value("updated_at").toString(), "yyyy-MM-dd hh:mm:ss");
    
    qCInfo(logData) << "服务端配置加载成功";
    return config;
}

bool Database::clearServerConfig()
{
    return executeQuery("DELETE FROM server_config");
}
