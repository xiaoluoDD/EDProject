#ifndef TCPCLIENT_H
#define TCPCLIENT_H

#include <QObject>
#include <QTcpSocket>
#include <QDateTime>
#include <QHostAddress>
#include "logger.h"

class TcpClient : public QObject
{
    Q_OBJECT

public:
    enum class ProtocolMode {
        Binary78,   // PLC 78字节二进制协议
        JsonText    // 服务端 JSON 文本协议
    };

    explicit TcpClient(QObject *parent = nullptr);
    ~TcpClient();

    void setProtocolMode(ProtocolMode mode);

    // 连接和断开
    bool connectToServer(const QString &ipAddress, quint16 port);
    bool isConnected() const;

public slots:
    void disconnectFromServer();

    // 发送数据
    bool sendData(const QByteArray &data);
    bool sendString(const QString &message);

    // 获取连接信息
    QString getServerAddress() const;
    quint16 getServerPort() const;

signals:
    void connected();
    void disconnected();
    void dataReceived(const QByteArray &data);
    void errorOccurred(const QString &error);
    void dataParsed(unsigned char status1, unsigned int value1, unsigned int value2,
                   unsigned char status2, unsigned int value3, unsigned int value4, const QString &timestamp);
    void newProtocolDataParsed(const QByteArray &agtSlots, const QList<unsigned int> &agtModelCodes,
                               unsigned char ed2Status, unsigned int ed2EntryModelCode, unsigned int ed2ExitModelCode,
                               unsigned char ed3Status, unsigned int ed3EntryModelCode, unsigned int ed3ExitModelCode,
                               unsigned char assemblyStatus, unsigned int assembly1ModelCode, unsigned int assembly2ModelCode, unsigned int assembly3ModelCode,
                               const QString &timestamp);

private slots:
    void onConnected();
    void onDisconnected();
    void onDataReceived();
    void onError(QAbstractSocket::SocketError error);

private:
    void logMessage(const QString &message);
    void processHexData(const QByteArray &data);
    void appendToLog(const QString &message, bool isError = false);

    QTcpSocket *m_socket;
    QString m_serverAddress;
    quint16 m_serverPort;
    bool m_isConnected;
    ProtocolMode m_protocolMode;
    
    // 数据解析相关成员变量
    QDateTime m_lastStatus1Time;
    QDateTime m_lastStatus2Time;
};

#endif // TCPCLIENT_H
