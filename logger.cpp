#include "logger.h"
#include <QApplication>
#include <QStandardPaths>
#include <QCoreApplication>
#include <QDebug>
#include <QDate>

// 定义日志分类
Q_LOGGING_CATEGORY(logMain, "main")
Q_LOGGING_CATEGORY(logData, "data")
Q_LOGGING_CATEGORY(logUI, "ui")
Q_LOGGING_CATEGORY(logED2, "ed2")

// 静态成员初始化
Logger* Logger::m_instance = nullptr;
QMutex Logger::m_mutex;

Logger* Logger::instance()
{
    QMutexLocker locker(&m_mutex);
    if (m_instance == nullptr) {
        m_instance = new Logger();
    }
    return m_instance;
}

Logger::Logger(QObject *parent)
    : QObject(parent)
    , m_logFile(nullptr)
    , m_logStream(nullptr)
    , m_logLevel(Info)
{
}

Logger::~Logger()
{
    if (m_logStream) {
        delete m_logStream;
        m_logStream = nullptr;
    }
    
    if (m_logFile) {
        m_logFile->close();
        delete m_logFile;
        m_logFile = nullptr;
    }
}

void Logger::initialize()
{
    QMutexLocker locker(&m_writeMutex);
    
    // 确保日志目录存在
    ensureLogDirectory();
    
    // 创建日志文件路径
    QString appDir = QCoreApplication::applicationDirPath();
    QString logDir = appDir + "/log";
    QString dateStr = QDateTime::currentDateTime().toString("yyyy-MM-dd");
    m_logFilePath = QString("%1/edproject_%2.log").arg(logDir).arg(dateStr);
    
    // 打开日志文件
    m_logFile = new QFile(m_logFilePath);
    if (!m_logFile->open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        qWarning() << "无法打开日志文件:" << m_logFilePath;
        return;
    }
    
    // 创建文本流
    m_logStream = new QTextStream(m_logFile);
    m_logStream->setEncoding(QStringConverter::Utf8);
    
    // 写入BOM以支持中文
    *m_logStream << "\xEF\xBB\xBF";
    
    // 安装全局消息处理器
    qInstallMessageHandler(messageHandler);
    
    // 写入初始化日志
    QString initMsg = QString("=== 电泳部品数据记录软件启动 === 时间: %1")
                     .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss"));
    *m_logStream << initMsg << Qt::endl;
    m_logStream->flush();
    
    // 直接写入日志系统初始化完成的消息，避免递归调用
    QString initCompleteMsg = QString("[%1] [INFO] [Logger] 日志系统初始化完成")
                             .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz"));
    *m_logStream << initCompleteMsg << Qt::endl;
    m_logStream->flush();

    m_logFileDate = QDate::currentDate();
}

void Logger::setLogLevel(LogLevel level)
{
    QMutexLocker locker(&m_writeMutex);
    m_logLevel = level;
    info("Logger", QString("日志级别设置为: %1").arg(level));
}

Logger::LogLevel Logger::getLogLevel() const
{
    return m_logLevel;
}

void Logger::debug(const QString &message)
{
    debug("General", message);
}

void Logger::info(const QString &message)
{
    info("General", message);
}

void Logger::warning(const QString &message)
{
    warning("General", message);
}

void Logger::critical(const QString &message)
{
    critical("General", message);
}

void Logger::debug(const QString &module, const QString &message)
{
    if (m_logLevel <= Debug) {
        writeToFile("DEBUG", module, message);
    }
}

void Logger::info(const QString &module, const QString &message)
{
    if (m_logLevel <= Info) {
        writeToFile("INFO", module, message);
    }
}

void Logger::warning(const QString &module, const QString &message)
{
    if (m_logLevel <= Warning) {
        writeToFile("WARNING", module, message);
    }
}

void Logger::critical(const QString &module, const QString &message)
{
    if (m_logLevel <= Critical) {
        writeToFile("CRITICAL", module, message);
    }
}

void Logger::ensureLogFileForCurrentDate()
{
    const QDate today = QDate::currentDate();
    if (!m_logFile || !m_logStream || !m_logFileDate.isValid() || today == m_logFileDate) {
        return;
    }

    delete m_logStream;
    m_logStream = nullptr;
    m_logFile->close();
    delete m_logFile;
    m_logFile = nullptr;

    ensureLogDirectory();
    QString appDir = QCoreApplication::applicationDirPath();
    QString logDir = appDir + "/log";
    QString dateStr = today.toString("yyyy-MM-dd");
    m_logFilePath = QString("%1/edproject_%2.log").arg(logDir).arg(dateStr);

    m_logFile = new QFile(m_logFilePath);
    if (!m_logFile->open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        qWarning() << "无法打开新日期日志文件:" << m_logFilePath;
        delete m_logFile;
        m_logFile = nullptr;
        m_logFileDate = QDate();
        return;
    }

    m_logStream = new QTextStream(m_logFile);
    m_logStream->setEncoding(QStringConverter::Utf8);
    if (m_logFile->size() == 0) {
        *m_logStream << "\xEF\xBB\xBF";
    }
    m_logFileDate = today;

    QString switchMsg = QString("[%1] [INFO] [Logger] 主日志已按自然日切换至文件: %2")
                        .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz"))
                        .arg(m_logFilePath);
    *m_logStream << switchMsg << Qt::endl;
    m_logStream->flush();
}

void Logger::writeToFile(const QString &level, const QString &module, const QString &message)
{
    QMutexLocker locker(&m_writeMutex);

    ensureLogFileForCurrentDate();

    if (!m_logStream || !m_logFile) {
        return;
    }
    
    // 检查文件大小，如果超过10MB则轮转
    if (m_logFile->size() > 10 * 1024 * 1024) {
        rotateLogFile();
    }
    
    QString formattedMessage = formatMessage(level, module, message);
    *m_logStream << formattedMessage << Qt::endl;
    m_logStream->flush();
    
    // 发送信号
    emit logMessage(formattedMessage);
}

QString Logger::formatMessage(const QString &level, const QString &module, const QString &message)
{
    QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
    return QString("[%1] [%2] [%3] %4")
           .arg(timestamp)
           .arg(level)
           .arg(module)
           .arg(message);
}

void Logger::ensureLogDirectory()
{
    QString appDir = QCoreApplication::applicationDirPath();
    QString logDir = appDir + "/log";
    
    QDir dir;
    if (!dir.exists(logDir)) {
        if (!dir.mkpath(logDir)) {
            qWarning() << "无法创建日志目录:" << logDir;
        }
    }
}

void Logger::rotateLogFile()
{
    if (m_logStream) {
        delete m_logStream;
        m_logStream = nullptr;
    }
    
    if (m_logFile) {
        m_logFile->close();
        
        // 重命名当前日志文件
        QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss");
        QString rotatedPath = m_logFilePath + "." + timestamp;
        QFile::rename(m_logFilePath, rotatedPath);
        
        delete m_logFile;
        m_logFile = nullptr;
    }
    
    // 重新打开日志文件（不可再调用 info/writeToFile，避免在 m_writeMutex 内重入死锁）
    m_logFile = new QFile(m_logFilePath);
    if (m_logFile->open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        m_logStream = new QTextStream(m_logFile);
        m_logStream->setEncoding(QStringConverter::Utf8);
        *m_logStream << "\xEF\xBB\xBF";
        QString rotMsg = QString("[%1] [INFO] [Logger] 日志文件已轮转")
                         .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz"));
        *m_logStream << rotMsg << Qt::endl;
        m_logStream->flush();
    }
}

void Logger::messageHandler(QtMsgType type, const QMessageLogContext &context, const QString &msg)
{
    Logger* logger = Logger::instance();
    if (!logger) {
        return;
    }

    QString level;
    switch (type) {
        case QtDebugMsg:
            level = "DEBUG";
            break;
        case QtInfoMsg:
            level = "INFO";
            break;
        case QtWarningMsg:
            level = "WARNING";
            break;
        case QtCriticalMsg:
            level = "CRITICAL";
            break;
        case QtFatalMsg:
            level = "FATAL";
            break;
    }
    
    QString module = QString(context.category);
    if (module.isEmpty()) {
        module = "Unknown";
    }
    
    QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
    QString formattedMessage = QString("[%1] [%2] [%3] %4")
                              .arg(timestamp)
                              .arg(level)
                              .arg(module)
                              .arg(msg);
    
    QMutexLocker locker(&logger->m_writeMutex);
    logger->ensureLogFileForCurrentDate();
    if (!logger->m_logStream || !logger->m_logFile) {
        return;
    }
    *logger->m_logStream << formattedMessage << Qt::endl;
    logger->m_logStream->flush();
    
    // 如果是致命错误，退出程序
    if (type == QtFatalMsg) {
        abort();
    }
}
