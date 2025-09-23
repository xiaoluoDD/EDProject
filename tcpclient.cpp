#include "tcpclient.h"
#include <QHostAddress>
#include <QNetworkInterface>

TcpClient::TcpClient(QObject *parent)
    : QObject(parent)
    , m_socket(new QTcpSocket(this))
    , m_heartbeatTimer(new QTimer(this))
    , m_serverPort(0)
    , m_isConnected(false)
{
    qCInfo(logData) << "TcpClient初始化";
    
    // 连接信号和槽
    connect(m_socket, &QTcpSocket::connected, this, &TcpClient::onConnected);
    connect(m_socket, &QTcpSocket::disconnected, this, &TcpClient::onDisconnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &TcpClient::onDataReceived);
    connect(m_socket, QOverload<QAbstractSocket::SocketError>::of(&QAbstractSocket::errorOccurred),
            this, &TcpClient::onError);
    
    // 设置心跳定时器
    setupHeartbeatTimer();
    
    qCInfo(logData) << "TcpClient初始化完成";
}

TcpClient::~TcpClient()
{
    qCInfo(logData) << "TcpClient析构函数";
    if (m_isConnected) {
        disconnectFromServer();
    }
}

bool TcpClient::connectToServer(const QString &ipAddress, quint16 port)
{
    qCInfo(logData) << QString("尝试连接到服务器: %1:%2").arg(ipAddress).arg(port);
    
    if (m_isConnected) {
        qCWarning(logData) << "已经连接到服务器，请先断开连接";
        return false;
    }
    
    m_serverAddress = ipAddress;
    m_serverPort = port;
    
    // 连接到服务器
    m_socket->connectToHost(QHostAddress(ipAddress), port);
    
    // 等待连接结果（最多5秒）
    if (m_socket->waitForConnected(5000)) {
        qCInfo(logData) << QString("成功连接到服务器: %1:%2").arg(ipAddress).arg(port);
        return true;
    } else {
        QString errorMsg = QString("连接失败: %1").arg(m_socket->errorString());
        qCWarning(logData) << errorMsg;
        emit errorOccurred(errorMsg);
        return false;
    }
}

void TcpClient::disconnectFromServer()
{
    qCInfo(logData) << "断开与服务器的连接";
    
    if (m_isConnected) {
        m_heartbeatTimer->stop();
        m_socket->disconnectFromHost();
        if (m_socket->state() != QAbstractSocket::UnconnectedState) {
            m_socket->waitForDisconnected(3000);
        }
    }
}

bool TcpClient::isConnected() const
{
    return m_isConnected && m_socket->state() == QAbstractSocket::ConnectedState;
}

bool TcpClient::sendData(const QByteArray &data)
{
    if (!m_isConnected) {
        qCWarning(logData) << "未连接到服务器，无法发送数据";
        return false;
    }
    
    qint64 bytesWritten = m_socket->write(data);
    if (bytesWritten == data.size()) {
        qCInfo(logData) << QString("成功发送数据，大小: %1 字节").arg(data.size());
        return true;
    } else {
        qCWarning(logData) << QString("发送数据失败，期望: %1 字节，实际: %2 字节")
                          .arg(data.size()).arg(bytesWritten);
        return false;
    }
}

bool TcpClient::sendString(const QString &message)
{
    QByteArray data = message.toUtf8();
    return sendData(data);
}

QString TcpClient::getServerAddress() const
{
    return m_serverAddress;
}

quint16 TcpClient::getServerPort() const
{
    return m_serverPort;
}

QDateTime TcpClient::getLastHeartbeat() const
{
    return m_lastHeartbeat;
}

void TcpClient::onConnected()
{
    qCInfo(logData) << "TCP连接已建立";
    m_isConnected = true;
    m_lastHeartbeat = QDateTime::currentDateTime();
    
    // 启动心跳定时器
    m_heartbeatTimer->start();
    
    emit connected();
}

void TcpClient::onDisconnected()
{
    qCInfo(logData) << "TCP连接已断开";
    m_isConnected = false;
    
    // 停止心跳定时器
    m_heartbeatTimer->stop();
    
    emit disconnected();
}

void TcpClient::onDataReceived()
{
    QByteArray data = m_socket->readAll();
    qCInfo(logData) << QString("接收到数据，大小: %1 字节").arg(data.size());
    
    // 检查是否是心跳包
    QString message = QString::fromUtf8(data);
    if (message.trimmed() == "HEARTBEAT") {
        m_lastHeartbeat = QDateTime::currentDateTime();
        emit heartbeatReceived();
        qCDebug(logData) << "收到心跳包";
    } else {
        emit dataReceived(data);
    }
}

void TcpClient::onError(QAbstractSocket::SocketError error)
{
    QString errorString;
    switch (error) {
        case QAbstractSocket::ConnectionRefusedError:
            errorString = "连接被拒绝";
            break;
        case QAbstractSocket::RemoteHostClosedError:
            errorString = "远程主机关闭连接";
            break;
        case QAbstractSocket::HostNotFoundError:
            errorString = "找不到主机";
            break;
        case QAbstractSocket::SocketTimeoutError:
            errorString = "连接超时";
            break;
        case QAbstractSocket::NetworkError:
            errorString = "网络错误";
            break;
        default:
            errorString = QString("Socket错误: %1").arg(error);
            break;
    }
    
    qCWarning(logData) << QString("TCP错误: %1").arg(errorString);
    emit errorOccurred(errorString);
}

void TcpClient::sendHeartbeat()
{
    if (m_isConnected) {
        sendString("HEARTBEAT");
        qCDebug(logData) << "发送心跳包";
    }
}

void TcpClient::setupHeartbeatTimer()
{
    // 每30秒发送一次心跳
    m_heartbeatTimer->setInterval(30000);
    connect(m_heartbeatTimer, &QTimer::timeout, this, &TcpClient::sendHeartbeat);
}

void TcpClient::logMessage(const QString &message)
{
    qCInfo(logData) << QString("[TCP] %1").arg(message);
}
