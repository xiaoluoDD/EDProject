#include "tcpclient.h"
#include <QHostAddress>
#include <QNetworkInterface>
#include <QDebug>
#include <QRegularExpression>

TcpClient::TcpClient(QObject *parent)
    : QObject(parent)
    , m_socket(new QTcpSocket(this))
    , m_serverPort(0)
    , m_isConnected(false)
    , m_protocolMode(ProtocolMode::Binary78)
{
    qCInfo(logData) << "TcpClient初始化";
    
    // 连接信号和槽
    connect(m_socket, &QTcpSocket::connected, this, &TcpClient::onConnected);
    connect(m_socket, &QTcpSocket::disconnected, this, &TcpClient::onDisconnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &TcpClient::onDataReceived);
    connect(m_socket, QOverload<QAbstractSocket::SocketError>::of(&QAbstractSocket::errorOccurred),
            this, &TcpClient::onError);
    
    qCInfo(logData) << "TcpClient初始化完成";
}

TcpClient::~TcpClient()
{
    qCInfo(logData) << "TcpClient析构函数";
    if (m_isConnected) {
        disconnectFromServer();
    }
}

void TcpClient::setProtocolMode(ProtocolMode mode)
{
    m_protocolMode = mode;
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
    
    // 确保在工作线程中创建QHostAddress，避免线程问题
    // 先解析IP地址，确保在工作线程中完成
    QHostAddress hostAddress;
    if (!hostAddress.setAddress(ipAddress)) {
        // 如果不是IP地址，可能是主机名，需要DNS解析
        // 这种情况下connectToHost会自动处理DNS解析
        hostAddress = QHostAddress();
    }
    
    // 连接到服务器
    if (hostAddress.isNull()) {
        // 使用主机名连接（会自动DNS解析）
        m_socket->connectToHost(ipAddress, port);
    } else {
        // 使用IP地址连接
        m_socket->connectToHost(hostAddress, port);
    }
    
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
        m_socket->flush();  // 立即刷新缓冲区，确保数据发送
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

void TcpClient::onConnected()
{
    qCInfo(logData) << "TCP连接已建立";
    m_isConnected = true;
    
    emit connected();
}

void TcpClient::onDisconnected()
{
    qCInfo(logData) << "TCP连接已断开";
    m_isConnected = false;
    
    emit disconnected();
}

void TcpClient::onDataReceived()
{
    QByteArray data = m_socket->readAll();
    qCInfo(logData) << QString("接收到数据，大小: %1 字节").arg(data.size());
    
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
    } else if (m_protocolMode == ProtocolMode::JsonText) {
        emit dataReceived(data);
    } else {
        // 处理二进制数据
        processHexData(data);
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

void TcpClient::logMessage(const QString &message)
{
    qCInfo(logData) << QString("[TCP] %1").arg(message);
}

void TcpClient::processHexData(const QByteArray &data)
{
    qDebug() << "接收到数据，长度:" << data.size() << "字节";
    
    // 检查数据长度是否为78字节
    if (data.size() != 78) {
        QString errorMsg = QString("接收数据长度不正确: %1 字节，期望: 78 字节").arg(data.size());
        appendToLog(errorMsg, true);
        qWarning() << errorMsg;
        return;
    }
    
    // 检查前4个字节是否为固定的 60 00 4A 00
    QByteArray header = data.left(4);
    QByteArray expectedHeader = QByteArray::fromHex("60004A00");
    
    if (header != expectedHeader) {
        QString errorMsg = QString("接收数据头部不匹配，期望: 60 00 4A 00，实际: %1")
                          .arg(header.toHex(' ').toUpper());
        appendToLog(errorMsg, true);
        qWarning() << errorMsg;
        return;
    }
    
    qDebug() << "数据格式验证通过，开始解析新协议数据";
    
    // 检查数据长度是否为78字节（总长度固定为78字节）
    if (data.size() != 78) {
        QString errorMsg = QString("接收数据长度不正确: %1 字节，期望: 78 字节").arg(data.size());
        appendToLog(errorMsg, true);
        qWarning() << errorMsg;
        return;
    }
    
    // 解析第五到第十字节（索引4-9）：AGT滑槽记录，每个字节4种状态
    // 1=实托盘搬入，2=实托盘搬出，4=空托盘搬入，8=空托盘搬出
    QByteArray agtSlots = data.mid(4, 6);  // 提取6个字节
    
    // 解析第十一、十二字节（索引10-11）：ED2和ED3状态
    // 1=入口，2=出口，3=同时入口出口
    unsigned char ed2Status = static_cast<unsigned char>(data.at(10));
    unsigned char ed3Status = static_cast<unsigned char>(data.at(11));
    
    // 解析第十三字节（索引12）：总装记录，位标志
    // 1=总装1，2=总装2，4=总装3（可能组合，如3=总装1+总装2，5=总装1+总装3，7=总装1+总装2+总装3）
    unsigned char assemblyStatus = static_cast<unsigned char>(data.at(12));
    
    // 解析车型代码（每个车型占2个字节，高低位颠倒）
    // 第15-16字节（索引14-15）：第一个AGT滑槽记录的车型
    // 第17-18字节（索引16-17）：第二个AGT滑槽记录的车型
    // 第19-20字节（索引18-19）：第三个AGT滑槽记录的车型
    // 第21-22字节（索引20-21）：第四个AGT滑槽记录的车型
    // 第23-24字节（索引22-23）：第五个AGT滑槽记录的车型
    // 第25-26字节（索引24-25）：第六个AGT滑槽记录的车型
    // 第27-28字节（索引26-27）：ED2入口车型
    // 第29-30字节（索引28-29）：ED2出口车型
    // 第31-32字节（索引30-31）：ED3入口车型
    // 第33-34字节（索引32-33）：ED3出口车型
    // 第35-36字节（索引34-35）：总装1车型
    // 第37-38字节（索引36-37）：总装2车型
    // 第39-40字节（索引38-39）：总装3车型
    
    QList<unsigned int> agtModelCodes;
    for (int i = 0; i < 6; i++) {
        int baseIndex = 14 + i * 2;  // 从索引14开始，每个车型占2个字节
        unsigned char lowByte = static_cast<unsigned char>(data.at(baseIndex));
        unsigned char highByte = static_cast<unsigned char>(data.at(baseIndex + 1));
        unsigned int modelCode = (highByte << 8) | lowByte;  // 高低位颠倒组合
        agtModelCodes.append(modelCode);
    }
    
    // ED2入口车型（索引26-27）
    unsigned char ed2EntryLow = static_cast<unsigned char>(data.at(26));
    unsigned char ed2EntryHigh = static_cast<unsigned char>(data.at(27));
    unsigned int ed2EntryModelCode = (ed2EntryHigh << 8) | ed2EntryLow;
    
    // ED2出口车型（索引28-29）
    unsigned char ed2ExitLow = static_cast<unsigned char>(data.at(28));
    unsigned char ed2ExitHigh = static_cast<unsigned char>(data.at(29));
    unsigned int ed2ExitModelCode = (ed2ExitHigh << 8) | ed2ExitLow;
    
    // ED3入口车型（索引30-31）
    unsigned char ed3EntryLow = static_cast<unsigned char>(data.at(30));
    unsigned char ed3EntryHigh = static_cast<unsigned char>(data.at(31));
    unsigned int ed3EntryModelCode = (ed3EntryHigh << 8) | ed3EntryLow;
    
    // ED3出口车型（索引32-33）
    unsigned char ed3ExitLow = static_cast<unsigned char>(data.at(32));
    unsigned char ed3ExitHigh = static_cast<unsigned char>(data.at(33));
    unsigned int ed3ExitModelCode = (ed3ExitHigh << 8) | ed3ExitLow;
    
    // 总装1车型（索引34-35）
    unsigned char assembly1Low = static_cast<unsigned char>(data.at(34));
    unsigned char assembly1High = static_cast<unsigned char>(data.at(35));
    unsigned int assembly1ModelCode = (assembly1High << 8) | assembly1Low;
    
    // 总装2车型（索引36-37）
    unsigned char assembly2Low = static_cast<unsigned char>(data.at(36));
    unsigned char assembly2High = static_cast<unsigned char>(data.at(37));
    unsigned int assembly2ModelCode = (assembly2High << 8) | assembly2Low;
    
    // 总装3车型（索引38-39）
    unsigned char assembly3Low = static_cast<unsigned char>(data.at(38));
    unsigned char assembly3High = static_cast<unsigned char>(data.at(39));
    unsigned int assembly3ModelCode = (assembly3High << 8) | assembly3Low;
    
    // 记录解析结果
    appendToLog(QString("AGT滑槽记录（字节5-10）: %1").arg(QString(agtSlots.toHex(' ').toUpper())), false);
    for (int i = 0; i < agtModelCodes.size(); i++) {
        appendToLog(QString("AGT滑槽%1车型代码: %2").arg(i + 1).arg(agtModelCodes[i]), false);
    }
    appendToLog(QString("ED2状态（字节11）: 0x%1, 入口车型: %2, 出口车型: %3")
                .arg(ed2Status, 2, 16, QChar('0')).arg(ed2EntryModelCode).arg(ed2ExitModelCode).toUpper(), false);
    appendToLog(QString("ED3状态（字节12）: 0x%1, 入口车型: %2, 出口车型: %3")
                .arg(ed3Status, 2, 16, QChar('0')).arg(ed3EntryModelCode).arg(ed3ExitModelCode).toUpper(), false);
    appendToLog(QString("总装记录（字节13）: 0x%1, 总装1车型: %2, 总装2车型: %3, 总装3车型: %4")
                .arg(assemblyStatus, 2, 16, QChar('0')).arg(assembly1ModelCode).arg(assembly2ModelCode).arg(assembly3ModelCode).toUpper(), false);
    
    // 发送新协议数据信号
    QString currentTime = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    emit newProtocolDataParsed(agtSlots, agtModelCodes, ed2Status, ed2EntryModelCode, ed2ExitModelCode,
                               ed3Status, ed3EntryModelCode, ed3ExitModelCode,
                               assemblyStatus, assembly1ModelCode, assembly2ModelCode, assembly3ModelCode, currentTime);

    // 收到正确数据后立即返回E0 00
    QByteArray ack;
    ack.append(static_cast<char>(0xE0));
    ack.append(static_cast<char>(0x00));
    
    // 确保数据立即发送，不等待缓冲区
    qint64 bytesWritten = m_socket->write(ack);
    if (bytesWritten == ack.size()) {
        m_socket->flush();  // 立即刷新缓冲区，确保数据发送到服务器
        appendToLog("已发送应答: E0 00", false);
    } else {
        qCWarning(logData) << QString("应答发送失败，期望: %1 字节，实际: %2 字节").arg(ack.size()).arg(bytesWritten);
        appendToLog(QString("应答发送失败: %1").arg(m_socket->errorString()), true);
    }
}

void TcpClient::appendToLog(const QString &message, bool isError)
{
    if (isError) {
        qCWarning(logData) << QString("[TCP解析] %1").arg(message);
    } else {
        qCInfo(logData) << QString("[TCP解析] %1").arg(message);
    }
}
