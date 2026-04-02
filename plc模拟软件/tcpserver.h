#ifndef TCPSERVER_H
#define TCPSERVER_H

#include <QTcpServer>
#include <QTcpSocket>
#include <QObject>
#include <QList>

class TcpServer : public QObject
{
    Q_OBJECT

public:
    explicit TcpServer(QObject *parent = nullptr);
    ~TcpServer();

    bool startServer(quint16 port);
    void stopServer();
    bool isListening() const;
    quint16 serverPort() const;

signals:
    void clientConnected();
    void clientDisconnected();
    void dataReceived(const QByteArray &data);
    void messageReceived(const QString &message);

public slots:
    void sendData(const QByteArray &data);

private slots:
    void onNewConnection();
    void onClientDisconnected();
    void onClientDataReceived();

private:
    QTcpServer *m_server;
    QList<QTcpSocket*> m_clients;
};

#endif // TCPSERVER_H

