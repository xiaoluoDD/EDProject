#ifndef CONNECTIONDISCONNECTLOG_H
#define CONNECTIONDISCONNECTLOG_H

#include <QString>
#include <QDateTime>
#include <QMutex>

/**
 * @brief 连接断开专用日志：记录 PLC 连接、服务端连接、AGT 客户端 的断开时间和次数
 * 写入独立文件 log/connection_disconnect_yyyy-MM-dd.log，与主日志分离
 */
class ConnectionDisconnectLog
{
public:
    /**
     * @brief 记录一次断开
     * @param connectionType 连接类型："PLC连接" / "服务端连接" / "AGT客户端"
     * @param disconnectCount 当前累计断开次数（从首次连接后的第 1 次断开开始计）
     * @param firstConnectedTime 本统计周期内首次连接时间（第1次断开时显示）
     * @param lastConnectedTime 上一次连接时间（第2次及以后断开时显示，用于计算连接时长）
     * @param extraInfo 可选附加信息（如 AGT 客户端 IP）
     */
    static void log(const QString &connectionType,
                    int disconnectCount,
                    const QDateTime &firstConnectedTime,
                    const QDateTime &lastConnectedTime,
                    const QString &extraInfo = QString());
};

#endif // CONNECTIONDISCONNECTLOG_H
