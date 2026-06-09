#include <QApplication>
#include "mainwindow.h"
#include "logger.h"
#include <QLocalServer>
#include <QLocalSocket>

namespace {
const char kSingleInstanceServerName[] = "EDProject_SingleInstance_Lock_v1";
const char kActivateToken[] = "ACTIVATE";
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // 设置应用程序信息
    app.setApplicationName("电泳部品数据记录软件");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("TOYOTA");

    // 单实例：若已有实例在运行，通知其置顶并退出本进程
    {
        QLocalSocket probe;
        probe.connectToServer(QString::fromLatin1(kSingleInstanceServerName));
        if (probe.waitForConnected(800)) {
            probe.write(kActivateToken);
            probe.flush();
            probe.waitForBytesWritten(2000);
            probe.disconnectFromServer();
            return 0;
        }
    }

    // 清理异常退出后可能残留的本地套接字文件（Unix）；Windows 管道由 removeServer 处理
    QLocalServer::removeServer(QString::fromLatin1(kSingleInstanceServerName));

    QLocalServer localServer;
    if (!localServer.listen(QString::fromLatin1(kSingleInstanceServerName))) {
        Logger *logger = Logger::instance();
        logger->initialize();
        logger->critical("Main", QStringLiteral("无法启动单实例服务：%1").arg(localServer.errorString()));
        return 1;
    }

    // 初始化日志系统
    Logger *logger = Logger::instance();
    logger->initialize();
    logger->info("Main", "应用程序启动");

    MainWindow window;

    QObject::connect(&localServer, &QLocalServer::newConnection, &window, [&localServer, &window]() {
        QLocalSocket *client = localServer.nextPendingConnection();
        if (!client) {
            return;
        }
        QObject::connect(client, &QLocalSocket::readyRead, client, [client, &window]() {
            client->readAll();
            QMetaObject::invokeMethod(&window, "bringToForeground", Qt::QueuedConnection);
        });
        QObject::connect(client, &QLocalSocket::disconnected, client, &QLocalSocket::deleteLater);
    });

    window.show();

    logger->info("Main", "主窗口已显示");

    const int result = app.exec();

    localServer.close();
    logger->info("Main", "应用程序退出");
    return result;
}
