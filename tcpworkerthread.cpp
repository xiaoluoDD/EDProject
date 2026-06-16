#include "tcpworkerthread.h"
#include "logger.h"
#include <QDebug>
#include <QTimer>

TcpWorkerThread::TcpWorkerThread(QObject *parent)
    : QThread(parent)
    , m_tcpClient(nullptr)
    , m_workerObject(nullptr)
    , m_shouldStop(false)
    , m_autoReconnect(false)
    , m_reconnectInterval(5000)
    , m_serverPort(0)
    , m_reconnectTimer(nullptr)
    , m_isManualDisconnect(false)
    , m_isSchedulingReconnectTimer(false)
    , m_protocolMode(TcpClient::ProtocolMode::Binary78)
{
    qCInfo(logData) << "TcpWorkerThread构造函数";
}

TcpWorkerThread::~TcpWorkerThread()
{
    qCInfo(logData) << "TcpWorkerThread析构函数";
    stop();
    wait(3000);  // 等待线程结束，最多3秒
}

void TcpWorkerThread::run()
{
    qCInfo(logData) << "TcpWorkerThread线程开始运行";
    
    // 创建工作对象和TcpClient
    m_workerObject = new QObject();
    m_workerObject->moveToThread(this);  // 先移动workerObject到当前线程
    
    m_tcpClient = new TcpClient(m_workerObject);
    m_tcpClient->setProtocolMode(m_protocolMode);
    
    // 将TcpClient移动到当前线程（这会同时移动其子对象socket）
    m_tcpClient->moveToThread(this);
    
    // 创建重连定时器（在工作线程中，使用workerObject作为父对象）
    m_reconnectTimer = new QTimer(m_workerObject);
    m_reconnectTimer->setSingleShot(true);
    connect(m_reconnectTimer, &QTimer::timeout, this, &TcpWorkerThread::attemptReconnect, Qt::DirectConnection);
    
    // 设置TcpClient
    setupTcpClient();
    
    // 发出线程准备就绪信号
    emit threadReady();
    
    // 启动事件循环
    exec();
    
    // 清理资源
    stopReconnectTimer();
    if (m_reconnectTimer) {
        m_reconnectTimer->deleteLater();
        m_reconnectTimer = nullptr;
    }
    
    if (m_tcpClient) {
        m_tcpClient->disconnectFromServer();
        m_tcpClient->deleteLater();
        m_tcpClient = nullptr;
    }
    
    if (m_workerObject) {
        m_workerObject->deleteLater();
        m_workerObject = nullptr;
    }
    
    qCInfo(logData) << "TcpWorkerThread线程结束";
}

void TcpWorkerThread::setupTcpClient()
{
    if (!m_tcpClient) {
        return;
    }
    
    // 连接TcpClient的信号到线程的信号（转发到主线程）
    // 注意：connected/disconnected/errorOccurred 使用 DirectConnection，因为它们需要在线程中处理重连逻辑
    connect(m_tcpClient, &TcpClient::connected, this, &TcpWorkerThread::onClientConnected, Qt::DirectConnection);
    connect(m_tcpClient, &TcpClient::disconnected, this, &TcpWorkerThread::onClientDisconnected, Qt::DirectConnection);
    connect(m_tcpClient, &TcpClient::dataReceived, this, &TcpWorkerThread::dataReceived, Qt::QueuedConnection);
    connect(m_tcpClient, &TcpClient::errorOccurred, this, &TcpWorkerThread::onClientError, Qt::DirectConnection);
    connect(m_tcpClient, &TcpClient::dataParsed, this, &TcpWorkerThread::dataParsed, Qt::QueuedConnection);
    connect(m_tcpClient, &TcpClient::newProtocolDataParsed, this, &TcpWorkerThread::newProtocolDataParsed, Qt::QueuedConnection);
    
    qCInfo(logData) << "TcpClient信号连接完成";
}

void TcpWorkerThread::stop()
{
    qCInfo(logData) << "停止TcpWorkerThread";
    m_shouldStop = true;
    
    if (m_tcpClient) {
        // 断开连接
        QMetaObject::invokeMethod(m_tcpClient, "disconnectFromServer", Qt::QueuedConnection);
    }
    
    // 退出事件循环
    quit();
}

void TcpWorkerThread::connectToServer(const QString &ipAddress, quint16 port)
{
    // 若当前不在工作线程（例如主线程启动时自动连接），则投递到工作线程执行，避免 waitForConnected 阻塞界面
    if (QThread::currentThread() != this) {
        if (!m_workerObject) {
            qCWarning(logData) << "工作线程未就绪，延迟重试连接";
            QTimer::singleShot(100, this, [this, ipAddress, port]() { connectToServer(ipAddress, port); });
            return;
        }
        QTimer::singleShot(0, m_workerObject, [this, ipAddress, port]() {
            performConnectToServer(ipAddress, port);
        });
        return;
    }
    performConnectToServer(ipAddress, port);
}

void TcpWorkerThread::performConnectToServer(const QString &ipAddress, quint16 port)
{
    if (!m_tcpClient) {
        qCWarning(logData) << "TcpClient未初始化，无法连接，请等待线程准备就绪";
        QTimer::singleShot(100, m_workerObject, [this, ipAddress, port]() {
            performConnectToServer(ipAddress, port);
        });
        return;
    }
    
    stopReconnectTimer();
    m_isManualDisconnect = false;
    m_serverAddress = ipAddress;
    m_serverPort = port;
    
    qCInfo(logData) << QString("工作线程中调用connectToServer: %1:%2").arg(ipAddress).arg(port);
    bool result = m_tcpClient->connectToServer(ipAddress, port);
    if (!result) {
        qCWarning(logData) << QString("连接失败: %1:%2").arg(ipAddress).arg(port);
        if (m_autoReconnect && !m_isManualDisconnect) {
            startReconnectTimer();
        }
    }
}

void TcpWorkerThread::disconnectFromServer()
{
    if (!m_tcpClient) {
        return;
    }
    
    // 标记为手动断开，停止自动重连
    m_isManualDisconnect = true;
    stopReconnectTimer();
    
    // 直接调用，因为已经在工作线程中
    m_tcpClient->disconnectFromServer();
}

void TcpWorkerThread::sendData(const QByteArray &data)
{
    if (!m_tcpClient) {
        qCWarning(logData) << "TcpClient未初始化，无法发送数据";
        return;
    }
    
    // 直接调用，因为已经在工作线程中
    m_tcpClient->sendData(data);
}

void TcpWorkerThread::sendString(const QString &message)
{
    if (!m_tcpClient) {
        qCWarning(logData) << "TcpClient未初始化，无法发送数据";
        return;
    }
    
    // 直接调用，因为已经在工作线程中
    m_tcpClient->sendString(message);
}

void TcpWorkerThread::queryConnectionStatus()
{
    if (!m_tcpClient) {
        emit connectionStatusReceived(false);
        return;
    }
    
    // 直接调用，因为已经在工作线程中
    bool connected = m_tcpClient->isConnected();
    emit connectionStatusReceived(connected);
}

void TcpWorkerThread::setProtocolMode(TcpClient::ProtocolMode mode)
{
    m_protocolMode = mode;
    if (m_tcpClient) {
        m_tcpClient->setProtocolMode(mode);
    }
}

void TcpWorkerThread::setReconnectConfig(bool autoReconnect, int reconnectInterval)
{
    m_autoReconnect = autoReconnect;
    m_reconnectInterval = reconnectInterval > 0 ? reconnectInterval : 5000;  // 默认5秒
    
    qCInfo(logData) << QString("设置重连配置 - 自动重连: %1, 重连间隔: %2 毫秒")
                    .arg(autoReconnect ? "是" : "否").arg(m_reconnectInterval);
}

void TcpWorkerThread::stopAutoReconnect()
{
    m_isManualDisconnect = true;
    stopReconnectTimer();
    qCInfo(logData) << "停止自动重连";
}

void TcpWorkerThread::attemptReconnect()
{
    if (m_shouldStop || m_isManualDisconnect) {
        qCInfo(logData) << "停止重连：线程已停止或手动断开";
        return;
    }
    
    if (!m_autoReconnect) {
        qCInfo(logData) << "停止重连：自动重连已禁用";
        return;
    }
    
    if (m_serverAddress.isEmpty() || m_serverPort == 0) {
        qCWarning(logData) << "停止重连：服务器地址或端口无效";
        return;
    }
    
    if (m_tcpClient && m_tcpClient->isConnected()) {
        qCInfo(logData) << "已连接，无需重连";
        return;
    }
    
    qCInfo(logData) << QString("尝试自动重连到服务器: %1:%2").arg(m_serverAddress).arg(m_serverPort);
    bool result = m_tcpClient->connectToServer(m_serverAddress, m_serverPort);
    
    if (!result) {
        // 连接失败，继续重连
        qCWarning(logData) << QString("重连失败，将在 %1 毫秒后重试").arg(m_reconnectInterval);
        startReconnectTimer();
    } else {
        qCInfo(logData) << "重连成功";
    }
}

void TcpWorkerThread::onClientConnected()
{
    // 连接成功，停止重连定时器
    stopReconnectTimer();
    m_isManualDisconnect = false;  // 重置手动断开标志
    
    // 转发连接信号
    emit connected();
}

void TcpWorkerThread::onClientDisconnected()
{
    // 检查当前线程
    QThread* currentThread = QThread::currentThread();
    qCDebug(logData) << QString("onClientDisconnected 当前线程: %1, 工作线程: %2")
                     .arg(reinterpret_cast<quintptr>(currentThread))
                     .arg(reinterpret_cast<quintptr>(this));
    
    // 转发断开信号到主线程
    emit disconnected();
    
    // 如果不是手动断开且启用了自动重连，则启动重连定时器
    if (!m_isManualDisconnect && m_autoReconnect && !m_serverAddress.isEmpty() && m_serverPort > 0) {
        qCInfo(logData) << QString("连接断开，将在 %1 毫秒后自动重连").arg(m_reconnectInterval);
        // 如果不在工作线程，使用invokeMethod调度到工作线程
        if (currentThread != this) {
            QMetaObject::invokeMethod(this, "startReconnectTimer", Qt::QueuedConnection);
        } else {
            startReconnectTimer();
        }
    }
}

void TcpWorkerThread::onClientError(const QString &error)
{
    // 检查当前线程
    QThread* currentThread = QThread::currentThread();
    qCDebug(logData) << QString("onClientError 当前线程: %1, 工作线程: %2")
                     .arg(reinterpret_cast<quintptr>(currentThread))
                     .arg(reinterpret_cast<quintptr>(this));
    
    // 转发错误信号到主线程
    emit errorOccurred(error);
    
    // 如果不是手动断开且启用了自动重连，且当前未连接，则启动重连定时器
    if (!m_isManualDisconnect && m_autoReconnect && !m_serverAddress.isEmpty() && m_serverPort > 0) {
        // 检查当前是否已连接，如果未连接则启动重连
        if (m_tcpClient && !m_tcpClient->isConnected()) {
            qCInfo(logData) << QString("连接错误，将在 %1 毫秒后自动重连").arg(m_reconnectInterval);
            // 如果不在工作线程，使用invokeMethod调度到工作线程
            if (currentThread != this) {
                QMetaObject::invokeMethod(this, "startReconnectTimer", Qt::QueuedConnection);
            } else {
                startReconnectTimer();
            }
        }
    }
}

void TcpWorkerThread::startReconnectTimer()
{
    if (!m_reconnectTimer) {
        qCWarning(logData) << "重连定时器未初始化，无法启动";
        m_isSchedulingReconnectTimer = false;
        return;
    }
    
    // 如果线程已停止，直接返回
    if (m_shouldStop || !isRunning()) {
        qCDebug(logData) << "线程已停止，无法启动重连定时器";
        m_isSchedulingReconnectTimer = false;
        return;
    }
    
    // 确保在工作线程中执行
    if (QThread::currentThread() != this) {
        // 如果已经在调度中，避免重复调度（防止无限循环）
        if (m_isSchedulingReconnectTimer) {
            qCDebug(logData) << "startReconnectTimer已在调度中，跳过重复调度";
            return;
        }
        
        m_isSchedulingReconnectTimer = true;
        // 使用QMetaObject::invokeMethod调度到工作线程
        // 使用Qt::QueuedConnection确保异步执行
        bool success = QMetaObject::invokeMethod(this, "startReconnectTimer", Qt::QueuedConnection);
        if (!success) {
            // 如果invokeMethod失败，重置标志并记录警告
            qCWarning(logData) << "无法调度startReconnectTimer到工作线程，invokeMethod失败";
            m_isSchedulingReconnectTimer = false;
        }
        return;
    }
    
    // 重置调度标志（现在在工作线程中）
    m_isSchedulingReconnectTimer = false;
    
    stopReconnectTimer();  // 先停止现有的定时器
    
    m_reconnectTimer->start(m_reconnectInterval);
    qCInfo(logData) << QString("启动重连定时器，%1 毫秒后重连").arg(m_reconnectInterval);
}

void TcpWorkerThread::stopReconnectTimer()
{
    if (m_reconnectTimer && m_reconnectTimer->isActive()) {
        m_reconnectTimer->stop();
        qCInfo(logData) << "停止重连定时器";
    }
    // 重置调度标志
    m_isSchedulingReconnectTimer = false;
}

