#ifndef LOGGER_H
#define LOGGER_H

#include <QObject>
#include <QLoggingCategory>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QDate>
#include <QMutex>
#include <QDir>

class Logger : public QObject
{
    Q_OBJECT

public:
    enum LogLevel {
        Debug = 0,
        Info = 1,
        Warning = 2,
        Critical = 3
    };

    static Logger* instance();
    
    // 初始化日志系统
    void initialize();
    
    // 设置日志级别
    void setLogLevel(LogLevel level);
    
    // 获取当前日志级别
    LogLevel getLogLevel() const;
    
    // 日志输出方法
    void debug(const QString &message);
    void info(const QString &message);
    void warning(const QString &message);
    void critical(const QString &message);
    
    // 带模块名的日志输出
    void debug(const QString &module, const QString &message);
    void info(const QString &module, const QString &message);
    void warning(const QString &module, const QString &message);
    void critical(const QString &module, const QString &message);

signals:
    void logMessage(const QString &message);

private:
    explicit Logger(QObject *parent = nullptr);
    ~Logger();
    
    // 单例模式
    static Logger* m_instance;
    static QMutex m_mutex;
    
    // 日志文件相关
    QFile* m_logFile;
    QTextStream* m_logStream;
    QString m_logFilePath;
    QDate m_logFileDate;  // 当前日志文件对应的自然日（跨日自动切换文件）
    
    // 日志级别
    LogLevel m_logLevel;
    
    // 线程安全
    QMutex m_writeMutex;
    
    // 内部方法
    void writeToFile(const QString &level, const QString &module, const QString &message);
    QString formatMessage(const QString &level, const QString &module, const QString &message);
    void ensureLogDirectory();
    void rotateLogFile();
    void ensureLogFileForCurrentDate();  // 若已跨自然日则切换到新的 edproject_yyyy-MM-dd.log
    
    // 静态消息处理器
    static void messageHandler(QtMsgType type, const QMessageLogContext &context, const QString &msg);
};

// 定义日志分类
Q_DECLARE_LOGGING_CATEGORY(logMain)
Q_DECLARE_LOGGING_CATEGORY(logData)
Q_DECLARE_LOGGING_CATEGORY(logUI)
Q_DECLARE_LOGGING_CATEGORY(logED2)

#endif // LOGGER_H
