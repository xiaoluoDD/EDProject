#include "tcpclient.h"
#include <QHostAddress>
#include <QNetworkInterface>
#include <QDebug>
#include <QRegularExpression>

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
        // 检查是否是十六进制字符串格式
        QString hexString = QString::fromUtf8(data).trimmed();
        QRegularExpression hexPattern("^[0-9A-Fa-f\\s]+$");
        if (hexPattern.match(hexString).hasMatch()) {
            // 是十六进制字符串，转换为二进制数据
            hexString.remove(QRegularExpression("\\s+")); // 移除所有空格
            if (hexString.length() % 2 == 0) {
                QByteArray binaryData = QByteArray::fromHex(hexString.toUtf8());
                qCInfo(logData) << QString("转换十六进制字符串为二进制数据，长度: %1 字节").arg(binaryData.size());
                processHexData(binaryData);
                emit dataReceived(binaryData);
            } else {
                qCWarning(logData) << "十六进制字符串长度不是偶数，无法转换";
            }
        } else {
            // 处理二进制数据
            processHexData(data);
            emit dataReceived(data);
        }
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

void TcpClient::processHexData(const QByteArray &data)
{
    qDebug() << "接收到数据，长度:" << data.size() << "字节";
    
    // 检查数据长度是否为70字节
    if (data.size() != 70) {
        QString errorMsg = QString("接收数据长度不正确: %1 字节，期望: 70 字节").arg(data.size());
        appendToLog(errorMsg, true);
        qWarning() << errorMsg;
        return;
    }
    
    // 检查前4个字节是否为固定的 60 00 42 00
    QByteArray header = data.left(4);
    QByteArray expectedHeader = QByteArray::fromHex("60004200");
    
    if (header != expectedHeader) {
        QString errorMsg = QString("接收数据头部不匹配，期望: 60 00 42 00，实际: %1")
                          .arg(header.toHex(' ').toUpper());
        appendToLog(errorMsg, true);
        qWarning() << errorMsg;
        return;
    }
    
    qDebug() << "数据格式验证通过，开始解析数据";
    
    // 解析第5个字节（载荷的第1个字节）
    unsigned char statusByte = static_cast<unsigned char>(data.at(4));
    QString statusDescription;
    unsigned int value1 = 0, value2 = 0;
    
    switch (statusByte) {
        case 0x00:
            statusDescription = "空";
            appendToLog(QString("状态: %1 (0x%2) - 空").arg(statusByte).arg(statusByte, 2, 16, QChar('0')).toUpper(), false);
            break;
        case 0x01:
            statusDescription = "满托送入";
            appendToLog(QString("状态: %1 (0x%2) - 满托送入").arg(statusByte).arg(statusByte, 2, 16, QChar('0')).toUpper(), false);
            break;
        case 0x04:
            statusDescription = "满托送出";
            appendToLog(QString("状态: %1 (0x%2) - 满托送出").arg(statusByte).arg(statusByte, 2, 16, QChar('0')).toUpper(), false);
            break;
        default:
            statusDescription = QString("未知状态(0x%1)").arg(statusByte, 2, 16, QChar('0')).toUpper();
            appendToLog(QString("状态: %1 (0x%2) - 未知状态").arg(statusByte).arg(statusByte, 2, 16, QChar('0')).toUpper(), true);
            break;
    }
    
    // 如果状态不为00，解析第7-8字节和第9-10字节
    if (statusByte != 0x00) {
        // 检查数据长度是否足够
        if (data.size() >= 10) {
            // 解析第7-8字节（高低位颠倒组合）- 滑槽1的车型
            unsigned char byte7 = static_cast<unsigned char>(data.at(6));  // 第7字节
            unsigned char byte8 = static_cast<unsigned char>(data.at(7));  // 第8字节
            value1 = (byte8 << 8) | byte7;  // 高低位颠倒组合
            
            // 解析第9-10字节（高低位颠倒组合）- 滑槽2的车型
            unsigned char byte9 = static_cast<unsigned char>(data.at(8));  // 第9字节
            unsigned char byte10 = static_cast<unsigned char>(data.at(9)); // 第10字节
            value2 = (byte10 << 8) | byte9;  // 高低位颠倒组合
            
            appendToLog(QString("滑槽1车型: 0x%1%2 (DEC: %3)").arg(byte8, 2, 16, QChar('0')).arg(byte7, 2, 16, QChar('0')).arg(value1).toUpper(), false);
            appendToLog(QString("滑槽2车型: 0x%1%2 (DEC: %3)").arg(byte10, 2, 16, QChar('0')).arg(byte9, 2, 16, QChar('0')).arg(value2).toUpper(), false);
            
            // 打印组合后的值
            appendToLog(QString("解析结果 - 状态: %1, 滑槽1车型: %2, 滑槽2车型: %3").arg(statusDescription).arg(value1, 4, 16, QChar('0')).arg(value2, 4, 16, QChar('0')).toUpper(), false);
        } else {
            appendToLog("数据长度不足，无法解析第7-10字节", true);
        }
    } else {
        appendToLog("状态为空，跳过第7-10字节解析", false);
    }
    
    // 解析第6个字节（载荷的第2个字节）
    unsigned char statusByte2 = static_cast<unsigned char>(data.at(5));
    QString statusDescription2;
    unsigned int value3 = 0, value4 = 0;
    
    switch (statusByte2) {
        case 0x00:
            statusDescription2 = "空";
            appendToLog(QString("状态2: %1 (0x%2) - 空").arg(statusByte2).arg(statusByte2, 2, 16, QChar('0')).toUpper(), false);
            break;
        case 0x01:
            statusDescription2 = "空托送入";
            appendToLog(QString("状态2: %1 (0x%2) - 空托送入").arg(statusByte2).arg(statusByte2, 2, 16, QChar('0')).toUpper(), false);
            break;
        case 0x04:
            statusDescription2 = "空托送出";
            appendToLog(QString("状态2: %1 (0x%2) - 空托送出").arg(statusByte2).arg(statusByte2, 2, 16, QChar('0')).toUpper(), false);
            break;
        default:
            statusDescription2 = QString("未知状态(0x%1)").arg(statusByte2, 2, 16, QChar('0')).toUpper();
            appendToLog(QString("状态2: %1 (0x%2) - 未知状态").arg(statusByte2).arg(statusByte2, 2, 16, QChar('0')).toUpper(), true);
            break;
    }
    
    // 如果状态2不为00，解析第39-40字节和第41-42字节
    if (statusByte2 != 0x00) {
        // 检查数据长度是否足够
        if (data.size() >= 42) {
            // 解析第39-40字节（高低位颠倒组合）
            unsigned char byte39 = static_cast<unsigned char>(data.at(38)); // 第39字节
            unsigned char byte40 = static_cast<unsigned char>(data.at(39)); // 第40字节
            value3 = (byte40 << 8) | byte39;  // 高低位颠倒组合
            
            // 解析第41-42字节（高低位颠倒组合）
            unsigned char byte41 = static_cast<unsigned char>(data.at(40)); // 第41字节
            unsigned char byte42 = static_cast<unsigned char>(data.at(41)); // 第42字节
            value4 = (byte42 << 8) | byte41;  // 高低位颠倒组合
            
            appendToLog(QString("第39-40字节: 0x%1%2 (DEC: %3)").arg(byte40, 2, 16, QChar('0')).arg(byte39, 2, 16, QChar('0')).arg(value3).toUpper(), false);
            appendToLog(QString("第41-42字节: 0x%1%2 (DEC: %3)").arg(byte42, 2, 16, QChar('0')).arg(byte41, 2, 16, QChar('0')).arg(value4).toUpper(), false);
            
            // 打印组合后的值
            appendToLog(QString("解析结果2 - 状态: %1, 值3: %2, 值4: %3").arg(statusDescription2).arg(value3, 4, 16, QChar('0')).arg(value4, 4, 16, QChar('0')).toUpper(), false);
        } else {
            appendToLog("数据长度不足，无法解析第39-42字节", true);
        }
    } else {
        appendToLog("状态2为空，跳过第39-42字节解析", false);
    }
    
    QDateTime now = QDateTime::currentDateTime();
    bool processStatus1 = false, processStatus2 = false;
    if (statusByte != 0x00) {
        if (m_lastStatus1Time.isNull() || m_lastStatus1Time.secsTo(now) >= 5) {
            processStatus1 = true;
            m_lastStatus1Time = now;
        } else {
            appendToLog("第5字节5秒内已处理，忽略本次数据");
        }
    }
    if (statusByte2 != 0x00) {
        if (m_lastStatus2Time.isNull() || m_lastStatus2Time.secsTo(now) >= 5) {
            processStatus2 = true;
            m_lastStatus2Time = now;
        } else {
            appendToLog("第6字节5秒内已处理，忽略本次数据");
        }
    }
    // 只有需要处理的才emit
    if (processStatus1 || processStatus2) {
        QString currentTime = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
        emit dataParsed(processStatus1 ? statusByte : 0x00, processStatus1 ? value1 : 0, processStatus1 ? value2 : 0,
                        processStatus2 ? statusByte2 : 0x00, processStatus2 ? value3 : 0, processStatus2 ? value4 : 0, currentTime);
    }

    // 收到正确数据后立即返回E0 00
    QByteArray ack;
    ack.append(static_cast<char>(0xE0));
    ack.append(static_cast<char>(0x00));
    m_socket->write(ack);
    appendToLog("已发送应答: E0 00", false);
}

void TcpClient::appendToLog(const QString &message, bool isError)
{
    if (isError) {
        qCWarning(logData) << QString("[TCP解析] %1").arg(message);
    } else {
        qCInfo(logData) << QString("[TCP解析] %1").arg(message);
    }
}
