#include "tcpserver.h"
#include <QDebug>

TcpServer::TcpServer(QObject *parent)
    : QObject(parent)
    , m_server(new QTcpServer(this))
{
    connect(m_server, &QTcpServer::newConnection, this, &TcpServer::onNewConnection);
}

TcpServer::~TcpServer()
{
    stopServer();
}

bool TcpServer::startServer(quint16 port)
{
    if (m_server->isListening()) {
        m_server->close();
    }

    if (m_server->listen(QHostAddress::Any, port)) {
        qDebug() << "TCP服务器启动成功，端口:" << port;
        return true;
    } else {
        qDebug() << "TCP服务器启动失败:" << m_server->errorString();
        return false;
    }
}

void TcpServer::stopServer()
{
    // 断开所有客户端
    for (QTcpSocket *client : m_clients) {
        client->disconnectFromHost();
        if (client->state() != QAbstractSocket::UnconnectedState) {
            client->waitForDisconnected(1000);
        }
        client->deleteLater();
    }
    m_clients.clear();

    // 停止服务器
    if (m_server->isListening()) {
        m_server->close();
        qDebug() << "TCP服务器已停止";
    }
}

bool TcpServer::isListening() const
{
    return m_server->isListening();
}

quint16 TcpServer::serverPort() const
{
    return m_server->serverPort();
}

void TcpServer::sendData(const QByteArray &data)
{
    if (m_clients.isEmpty()) {
        qDebug() << "没有连接的客户端";
        return;
    }

    // 向所有连接的客户端发送数据
    for (QTcpSocket *client : m_clients) {
        if (client->state() == QAbstractSocket::ConnectedState) {
            qint64 bytesWritten = client->write(data);
            if (bytesWritten == data.size()) {
                qDebug() << "数据发送成功，大小:" << data.size() << "字节";
            } else {
                qDebug() << "数据发送不完整，已发送:" << bytesWritten << "字节，总大小:" << data.size() << "字节";
            }
        }
    }
}

void TcpServer::onNewConnection()
{
    QTcpSocket *client = m_server->nextPendingConnection();
    if (client) {
        m_clients.append(client);
        connect(client, &QTcpSocket::disconnected, this, &TcpServer::onClientDisconnected);
        connect(client, &QTcpSocket::readyRead, this, &TcpServer::onClientDataReceived);

        qDebug() << "新客户端连接，IP:" << client->peerAddress().toString() << "端口:" << client->peerPort();
        emit clientConnected();
    }
}

void TcpServer::onClientDisconnected()
{
    QTcpSocket *client = qobject_cast<QTcpSocket*>(sender());
    if (client) {
        qDebug() << "客户端断开连接，IP:" << client->peerAddress().toString();
        m_clients.removeAll(client);
        client->deleteLater();
        emit clientDisconnected();
    }
}

void TcpServer::onClientDataReceived()
{
    QTcpSocket *client = qobject_cast<QTcpSocket*>(sender());
    if (client) {
        QByteArray data = client->readAll();
        qDebug() << "收到客户端数据，大小:" << data.size() << "字节";
        emit dataReceived(data);

        // 如果收到数据，发送应答 E0 00
        if (data.size() == 70) {
            QByteArray ack;
            ack.append(static_cast<char>(0xE0));
            ack.append(static_cast<char>(0x00));
            client->write(ack);
            qDebug() << "已发送应答: E0 00";
        }
    }
}

