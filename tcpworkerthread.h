#ifndef TCPWORKERTHREAD_H
#define TCPWORKERTHREAD_H

#include <QThread>
#include <QObject>
#include <QString>
#include <QTimer>
#include "tcpclient.h"

class TcpWorkerThread : public QThread
{
    Q_OBJECT

public:
    explicit TcpWorkerThread(QObject *parent = nullptr);
    ~TcpWorkerThread();

    // 线程控制
    void stop();

signals:
    // 转发TcpClient的信号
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
    void threadReady();  // 线程准备就绪信号

public slots:
    // TCP操作槽函数（在线程中执行）
    void connectToServer(const QString &ipAddress, quint16 port);
    void disconnectFromServer();
    void sendData(const QByteArray &data);
    void sendString(const QString &message);
    
    // 查询连接状态（通过信号返回结果）
    void queryConnectionStatus();
    
    // 设置重连配置
    void setReconnectConfig(bool autoReconnect, int reconnectInterval);

    // 设置数据协议模式（需在 connectToServer 前调用）
    void setProtocolMode(TcpClient::ProtocolMode mode);
    
    // 停止自动重连
    void stopAutoReconnect();

signals:
    // 查询结果信号
    void connectionStatusReceived(bool isConnected);

private slots:
    // 在工作线程中执行的实际连接（避免主线程调用时阻塞界面）
    void performConnectToServer(const QString &ipAddress, quint16 port);
    // 重连相关槽函数
    void attemptReconnect();
    void onClientConnected();
    void onClientDisconnected();
    void onClientError(const QString &error);
    void startReconnectTimer();  // 作为槽函数，确保可以在工作线程中调用

private:
    void run() override;
    void setupTcpClient();
    void stopReconnectTimer();

    TcpClient *m_tcpClient;
    QObject *m_workerObject;
    bool m_shouldStop;
    
    // 重连相关成员变量
    bool m_autoReconnect;
    int m_reconnectInterval;  // 重连间隔（毫秒）
    QString m_serverAddress;
    quint16 m_serverPort;
    QTimer *m_reconnectTimer;
    bool m_isManualDisconnect;  // 标记是否是手动断开（手动断开时不自动重连）
    bool m_isSchedulingReconnectTimer;  // 标记是否正在调度重连定时器，防止重复调度
    TcpClient::ProtocolMode m_protocolMode;
};

#endif // TCPWORKERTHREAD_H

