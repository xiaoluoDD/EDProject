#include "connectiondisconnectlog.h"
#include <QFile>
#include <QTextStream>
#include <QDir>
#include <QCoreApplication>

static QMutex s_logMutex;

void ConnectionDisconnectLog::log(const QString &connectionType,
                                  int disconnectCount,
                                  const QDateTime &firstConnectedTime,
                                  const QDateTime &lastConnectedTime,
                                  const QString &extraInfo)
{
    if (disconnectCount <= 0) {
        return;
    }
    QMutexLocker locker(&s_logMutex);
    QString appDir = QCoreApplication::applicationDirPath();
    QString logDir = appDir + "/log";
    QDir dir;
    if (!dir.exists(logDir)) {
        dir.mkpath(logDir);
    }
    QString dateStr = QDateTime::currentDateTime().toString("yyyy-MM-dd");
    QString filePath = QString("%1/connection_disconnect_%2.log").arg(logDir).arg(dateStr);
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        return;
    }
    QTextStream stream(&file);
    stream.setEncoding(QStringConverter::Utf8);
    if (file.size() == 0) {
        stream << "\xEF\xBB\xBF";
    }
    QDateTime disconnectTime = QDateTime::currentDateTime();
    QString timestamp = disconnectTime.toString("yyyy-MM-dd hh:mm:ss.zzz");
    QString line = QString("[%1] [%2] 第%3次断开 断开时间: %4")
                      .arg(timestamp)
                      .arg(connectionType)
                      .arg(disconnectCount)
                      .arg(disconnectTime.toString("yyyy-MM-dd hh:mm:ss"));
    if (disconnectCount == 1 && firstConnectedTime.isValid()) {
        line += QString(" 首次连接时间: %1").arg(firstConnectedTime.toString("yyyy-MM-dd hh:mm:ss"));
    } else if (disconnectCount > 1 && lastConnectedTime.isValid()) {
        line += QString(" 上一次连接时间: %1").arg(lastConnectedTime.toString("yyyy-MM-dd hh:mm:ss"));
    }
    if (!extraInfo.isEmpty()) {
        line += " " + extraInfo;
    }
    stream << line << Qt::endl;
    stream.flush();
    file.close();
}
