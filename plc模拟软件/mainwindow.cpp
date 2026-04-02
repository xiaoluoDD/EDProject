#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>
#include <QDateTime>
#include <QDebug>
#include <QTimer>
#include <QFont>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_tcpServer(new TcpServer(this))
    , m_cycleSendTimer(nullptr)
    , m_isCycleSending(false)
    , m_isSingleCommandPending(false)
{
    ui->setupUi(this);
    
    // 初始化循环发送定时器（必须在setupUI之前）
    m_cycleSendTimer = new QTimer(this);
    m_cycleSendTimer->setSingleShot(false);  // 重复触发
    
    setupUI();
    setupConnections();
    
    setWindowTitle("PLC模拟软件 - TCP服务端");
    resize(800, 600);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::setupUI()
{
    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);
    
    // 服务器控制区域
    QGroupBox *serverGroup = new QGroupBox("服务器控制", this);
    QHBoxLayout *serverLayout = new QHBoxLayout(serverGroup);
    
    serverLayout->addWidget(new QLabel("端口:", this));
    m_portSpinBox = new QSpinBox(this);
    m_portSpinBox->setRange(1, 65535);
    m_portSpinBox->setValue(8080);
    serverLayout->addWidget(m_portSpinBox);
    
    m_startButton = new QPushButton("启动服务器", this);
    m_stopButton = new QPushButton("停止服务器", this);
    m_stopButton->setEnabled(false);
    serverLayout->addWidget(m_startButton);
    serverLayout->addWidget(m_stopButton);
    
    serverLayout->addStretch();
    
    m_statusLabel = new QLabel("状态: 未启动", this);
    m_statusLabel->setStyleSheet("QLabel { font-weight: bold; color: red; }");
    serverLayout->addWidget(m_statusLabel);
    
    mainLayout->addWidget(serverGroup);
    
    // 使用标签页分类指令
    QTabWidget *tabWidget = new QTabWidget(this);
    
    // ED指令标签页
    QWidget *edTab = new QWidget(this);
    QGridLayout *edLayout = new QGridLayout(edTab);
    
    edLayout->addWidget(new QLabel("生产线:", this), 0, 0);
    m_edLineComboBox = new QComboBox(this);
    m_edLineComboBox->addItem("ED2", 2);
    m_edLineComboBox->addItem("ED3", 3);
    edLayout->addWidget(m_edLineComboBox, 0, 1);
    
    edLayout->addWidget(new QLabel("操作类型:", this), 1, 0);
    m_edOperationComboBox = new QComboBox(this);
    m_edOperationComboBox->addItem("入口", 0x01);
    m_edOperationComboBox->addItem("出口", 0x02);
    m_edOperationComboBox->addItem("同时入口出口", 0x03);
    edLayout->addWidget(m_edOperationComboBox, 1, 1);
    
    edLayout->addWidget(new QLabel("入口车型代码(10进制):", this), 2, 0);
    m_edEntryModelCodeSpinBox = new QSpinBox(this);
    m_edEntryModelCodeSpinBox->setRange(0, 65535);
    m_edEntryModelCodeSpinBox->setValue(4660);
    edLayout->addWidget(m_edEntryModelCodeSpinBox, 2, 1);
    
    edLayout->addWidget(new QLabel("出口车型代码(10进制):", this), 3, 0);
    m_edExitModelCodeSpinBox = new QSpinBox(this);
    m_edExitModelCodeSpinBox->setRange(0, 65535);
    m_edExitModelCodeSpinBox->setValue(4660);
    edLayout->addWidget(m_edExitModelCodeSpinBox, 3, 1);
    
    m_edSendButton = new QPushButton("发送ED指令", this);
    m_edSendButton->setStyleSheet("QPushButton { background-color: #2196F3; color: white; font-weight: bold; padding: 8px; }");
    edLayout->addWidget(m_edSendButton, 4, 0, 1, 2);
    
    edLayout->setRowStretch(5, 1);
    tabWidget->addTab(edTab, "ED指令");
    
    // AGT滑槽指令标签页
    QWidget *agtTab = new QWidget(this);
    QGridLayout *agtLayout = new QGridLayout(agtTab);
    
    agtLayout->addWidget(new QLabel("滑槽编号:", this), 0, 0);
    m_agtSlotComboBox = new QComboBox(this);
    for (int i = 1; i <= 6; i++) {
        m_agtSlotComboBox->addItem(QString("滑槽%1").arg(i), i - 1);
    }
    agtLayout->addWidget(m_agtSlotComboBox, 0, 1);
    
    agtLayout->addWidget(new QLabel("操作类型:", this), 1, 0);
    m_agtOperationComboBox = new QComboBox(this);
    m_agtOperationComboBox->addItem("实托盘搬入", 0x01);
    m_agtOperationComboBox->addItem("实托盘搬出", 0x02);
    m_agtOperationComboBox->addItem("空托盘搬入", 0x04);
    m_agtOperationComboBox->addItem("空托盘搬出", 0x08);
    agtLayout->addWidget(m_agtOperationComboBox, 1, 1);
    
    agtLayout->addWidget(new QLabel("车型代码(10进制):", this), 2, 0);
    m_agtModelCodeSpinBox = new QSpinBox(this);
    m_agtModelCodeSpinBox->setRange(0, 65535);
    m_agtModelCodeSpinBox->setValue(4660);
    QLabel *agtHexLabel = new QLabel("16进制: 0x1234", this);
    agtHexLabel->setStyleSheet("QLabel { color: blue; }");
    connect(m_agtModelCodeSpinBox, QOverload<int>::of(&QSpinBox::valueChanged), this, [agtHexLabel](int value) {
        agtHexLabel->setText(QString("16进制: 0x%1").arg(value, 4, 16, QChar('0')).toUpper());
    });
    agtLayout->addWidget(m_agtModelCodeSpinBox, 2, 1);
    agtLayout->addWidget(agtHexLabel, 2, 2);
    
    m_agtSendButton = new QPushButton("发送AGT滑槽指令", this);
    m_agtSendButton->setStyleSheet("QPushButton { background-color: #FF9800; color: white; font-weight: bold; padding: 8px; }");
    agtLayout->addWidget(m_agtSendButton, 3, 0, 1, 3);
    
    agtLayout->setRowStretch(4, 1);
    tabWidget->addTab(agtTab, "AGT滑槽指令");
    
    // 总装指令标签页
    QWidget *assemblyTab = new QWidget(this);
    QGridLayout *assemblyLayout = new QGridLayout(assemblyTab);
    
    m_assembly1CheckBox = new QCheckBox("总装1", this);
    m_assembly2CheckBox = new QCheckBox("总装2", this);
    m_assembly3CheckBox = new QCheckBox("总装3", this);
    m_assemblyBackupCheckBox = new QCheckBox("BACKUP", this);
    assemblyLayout->addWidget(m_assembly1CheckBox, 0, 0);
    assemblyLayout->addWidget(m_assembly2CheckBox, 0, 1);
    assemblyLayout->addWidget(m_assembly3CheckBox, 0, 2);
    assemblyLayout->addWidget(m_assemblyBackupCheckBox, 0, 3);
    
    assemblyLayout->addWidget(new QLabel("总装1车型代码(10进制):", this), 1, 0);
    m_assembly1ModelCodeSpinBox = new QSpinBox(this);
    m_assembly1ModelCodeSpinBox->setRange(0, 65535);
    m_assembly1ModelCodeSpinBox->setValue(4660);
    assemblyLayout->addWidget(m_assembly1ModelCodeSpinBox, 1, 1, 1, 2);
    
    assemblyLayout->addWidget(new QLabel("总装2车型代码(10进制):", this), 2, 0);
    m_assembly2ModelCodeSpinBox = new QSpinBox(this);
    m_assembly2ModelCodeSpinBox->setRange(0, 65535);
    m_assembly2ModelCodeSpinBox->setValue(4660);
    assemblyLayout->addWidget(m_assembly2ModelCodeSpinBox, 2, 1, 1, 2);
    
    assemblyLayout->addWidget(new QLabel("总装3车型代码(10进制):", this), 3, 0);
    m_assembly3ModelCodeSpinBox = new QSpinBox(this);
    m_assembly3ModelCodeSpinBox->setRange(0, 65535);
    m_assembly3ModelCodeSpinBox->setValue(4660);
    assemblyLayout->addWidget(m_assembly3ModelCodeSpinBox, 3, 1, 1, 2);
    
    m_assemblySendButton = new QPushButton("发送总装指令", this);
    m_assemblySendButton->setStyleSheet("QPushButton { background-color: #9C27B0; color: white; font-weight: bold; padding: 8px; }");
    assemblyLayout->addWidget(m_assemblySendButton, 4, 0, 1, 3);
    
    assemblyLayout->setRowStretch(5, 1);
    tabWidget->addTab(assemblyTab, "总装指令");
    
    mainLayout->addWidget(tabWidget);
    
    // 循环发送区域
    m_cycleSendGroup = new QGroupBox("循环发送", this);
    QHBoxLayout *cycleLayout = new QHBoxLayout(m_cycleSendGroup);
    
    cycleLayout->addWidget(new QLabel("间隔时间(毫秒):", this));
    m_cycleIntervalSpinBox = new QSpinBox(this);
    m_cycleIntervalSpinBox->setRange(100, 60000);
    m_cycleIntervalSpinBox->setValue(1000);
    m_cycleIntervalSpinBox->setSuffix(" ms");
    cycleLayout->addWidget(m_cycleIntervalSpinBox);
    
    m_startCycleButton = new QPushButton("开始循环发送", this);
    m_startCycleButton->setStyleSheet("QPushButton { background-color: #4CAF50; color: white; font-weight: bold; padding: 6px; }");
    m_stopCycleButton = new QPushButton("停止循环发送", this);
    m_stopCycleButton->setStyleSheet("QPushButton { background-color: #F44336; color: white; font-weight: bold; padding: 6px; }");
    m_stopCycleButton->setEnabled(false);
    cycleLayout->addWidget(m_startCycleButton);
    cycleLayout->addWidget(m_stopCycleButton);
    
    cycleLayout->addStretch();
    
    QLabel *cycleInfoLabel = new QLabel("循环发送空指令（所有状态和车型为00）", this);
    cycleInfoLabel->setStyleSheet("QLabel { color: #666; font-style: italic; }");
    cycleLayout->addWidget(cycleInfoLabel);
    
    mainLayout->addWidget(m_cycleSendGroup);
    
    // 日志显示区域
    QGroupBox *logGroup = new QGroupBox("通讯日志", this);
    QVBoxLayout *logLayout = new QVBoxLayout(logGroup);
    
    m_logTextEdit = new QTextEdit(this);
    m_logTextEdit->setReadOnly(true);
    m_logTextEdit->setFont(QFont("Consolas", 9));
    logLayout->addWidget(m_logTextEdit);
    
    mainLayout->addWidget(logGroup);
}

void MainWindow::setupConnections()
{
    connect(m_startButton, &QPushButton::clicked, this, &MainWindow::onStartServer);
    connect(m_stopButton, &QPushButton::clicked, this, &MainWindow::onStopServer);
    connect(m_tcpServer, &TcpServer::clientConnected, this, &MainWindow::onClientConnected);
    connect(m_tcpServer, &TcpServer::clientDisconnected, this, &MainWindow::onClientDisconnected);
    connect(m_tcpServer, &TcpServer::dataReceived, this, &MainWindow::onDataReceived);
    
    // ED指令连接
    connect(m_edSendButton, &QPushButton::clicked, this, &MainWindow::onSendEdCommand);
    
    // AGT滑槽指令连接
    connect(m_agtSendButton, &QPushButton::clicked, this, &MainWindow::onSendAgtCommand);
    connect(m_agtModelCodeSpinBox, QOverload<int>::of(&QSpinBox::valueChanged), this, &MainWindow::onAgtModelCodeChanged);
    
    // 总装指令连接
    connect(m_assemblySendButton, &QPushButton::clicked, this, &MainWindow::onSendAssemblyCommand);
    
    // 循环发送连接
    connect(m_startCycleButton, &QPushButton::clicked, this, &MainWindow::onStartCycleSend);
    connect(m_stopCycleButton, &QPushButton::clicked, this, &MainWindow::onStopCycleSend);
    connect(m_cycleSendTimer, &QTimer::timeout, this, &MainWindow::onCycleSendTimeout);
}

void MainWindow::onStartServer()
{
    quint16 port = static_cast<quint16>(m_portSpinBox->value());
    
    if (m_tcpServer->startServer(port)) {
        m_startButton->setEnabled(false);
        m_stopButton->setEnabled(true);
        m_portSpinBox->setEnabled(false);
        m_statusLabel->setText(QString("状态: 运行中 (端口:%1)").arg(port));
        m_statusLabel->setStyleSheet("QLabel { font-weight: bold; color: green; }");
        
        appendLog(QString("[%1] 服务器启动成功，端口: %2")
                 .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"))
                 .arg(port));
    } else {
        QMessageBox::warning(this, "错误", QString("服务器启动失败:\n%1").arg(m_tcpServer->serverPort()));
        appendLog(QString("[%1] 服务器启动失败")
                 .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss")));
    }
}

void MainWindow::onStopServer()
{
    m_tcpServer->stopServer();
    m_startButton->setEnabled(true);
    m_stopButton->setEnabled(false);
    m_portSpinBox->setEnabled(true);
    m_statusLabel->setText("状态: 未启动");
    m_statusLabel->setStyleSheet("QLabel { font-weight: bold; color: red; }");
    
    appendLog(QString("[%1] 服务器已停止")
             .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss")));
}

void MainWindow::onSendEdCommand()
{
    if (!m_tcpServer->isListening()) {
        QMessageBox::warning(this, "提示", "请先启动服务器！");
        return;
    }
    
    QByteArray command = generateEdCommand();
    if (command.isEmpty()) {
        QMessageBox::warning(this, "错误", "ED指令生成失败！");
        return;
    }
    
    QString lineName = m_edLineComboBox->currentText();
    QString operation = m_edOperationComboBox->currentText();
    QString logMessage = QString("[%1] 发送ED指令 (%2 %3): %4")
                        .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"))
                        .arg(lineName)
                        .arg(operation)
                        .arg(command.toHex(' ').toUpper());
    
    sendCommandWithPriority(command, logMessage);
}

void MainWindow::onSendAgtCommand()
{
    if (!m_tcpServer->isListening()) {
        QMessageBox::warning(this, "提示", "请先启动服务器！");
        return;
    }
    
    QByteArray command = generateAgtCommand();
    if (command.isEmpty()) {
        QMessageBox::warning(this, "错误", "AGT滑槽指令生成失败！");
        return;
    }
    
    int slotNum = m_agtSlotComboBox->currentData().toInt() + 1;
    QString operation = m_agtOperationComboBox->currentText();
    QString logMessage = QString("[%1] 发送AGT滑槽指令 (滑槽%2 %3): %4")
                        .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"))
                        .arg(slotNum)
                        .arg(operation)
                        .arg(command.toHex(' ').toUpper());
    
    sendCommandWithPriority(command, logMessage);
}

void MainWindow::onSendAssemblyCommand()
{
    if (!m_tcpServer->isListening()) {
        QMessageBox::warning(this, "提示", "请先启动服务器！");
        return;
    }
    
    // 检查是否至少选择了一个总装或BACKUP
    if (!m_assembly1CheckBox->isChecked() && 
        !m_assembly2CheckBox->isChecked() && 
        !m_assembly3CheckBox->isChecked() &&
        !m_assemblyBackupCheckBox->isChecked()) {
        QMessageBox::warning(this, "提示", "请至少选择一个总装或BACKUP！");
        return;
    }
    
    QByteArray command = generateAssemblyCommand();
    if (command.isEmpty()) {
        QMessageBox::warning(this, "错误", "总装指令生成失败！");
        return;
    }
    
    QStringList selected;
    if (m_assembly1CheckBox->isChecked()) selected << "总装1";
    if (m_assembly2CheckBox->isChecked()) selected << "总装2";
    if (m_assembly3CheckBox->isChecked()) selected << "总装3";
    if (m_assemblyBackupCheckBox->isChecked()) selected << "BACKUP";
    QString logMessage = QString("[%1] 发送总装指令 (%2): %3")
                        .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"))
                        .arg(selected.join("+"))
                        .arg(command.toHex(' ').toUpper());
    
    sendCommandWithPriority(command, logMessage);
}

void MainWindow::onEdModelCodeChanged()
{
    // 这个槽函数可以用于更新显示，如果需要的话
}

void MainWindow::onAgtModelCodeChanged()
{
    // 这个槽函数可以用于更新显示，如果需要的话
}

void MainWindow::onStartCycleSend()
{
    if (!m_tcpServer->isListening()) {
        QMessageBox::warning(this, "提示", "请先启动服务器！");
        return;
    }
    
    m_isCycleSending = true;
    m_startCycleButton->setEnabled(false);
    m_stopCycleButton->setEnabled(true);
    m_cycleIntervalSpinBox->setEnabled(false);
    
    // 立即发送一次
    onCycleSendTimeout();
    
    // 启动定时器
    m_cycleSendTimer->start(m_cycleIntervalSpinBox->value());
    
    appendLog(QString("[%1] 开始循环发送，间隔: %2 ms")
             .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"))
             .arg(m_cycleIntervalSpinBox->value()));
}

void MainWindow::onStopCycleSend()
{
    m_isCycleSending = false;
    m_cycleSendTimer->stop();
    m_startCycleButton->setEnabled(true);
    m_stopCycleButton->setEnabled(false);
    m_cycleIntervalSpinBox->setEnabled(true);
    
    appendLog(QString("[%1] 停止循环发送")
             .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss")));
}

void MainWindow::onCycleSendTimeout()
{
    // 如果有单条指令待发送，跳过本次循环
    if (m_isSingleCommandPending) {
        return;
    }
    
    QByteArray emptyCommand = generateEmptyCommand();
    m_tcpServer->sendData(emptyCommand);
    // 循环发送不写入日志
}

QByteArray MainWindow::generateEmptyCommand()
{
    QByteArray data(78, 0x00);  // 初始化78字节，全为0
    
    // 包头 (字节0-3): 60 00 4A 00
    data[0] = 0x60;
    data[1] = 0x00;
    data[2] = 0x4A;
    data[3] = 0x00;
    
    // 其余字节都是0x00（所有状态和车型都为00）
    
    return data;
}

void MainWindow::sendCommandWithPriority(const QByteArray &command, const QString &logMessage)
{
    // 如果正在循环发送，暂停循环
    bool wasCycleSending = m_isCycleSending;
    if (wasCycleSending) {
        m_cycleSendTimer->stop();
        m_isSingleCommandPending = true;
    }
    
    // 发送单条指令
    m_tcpServer->sendData(command);
    appendLog(logMessage);
    
    // 如果之前正在循环发送，恢复循环
    if (wasCycleSending) {
        // 延迟一小段时间后恢复循环，确保单条指令已发送
        QTimer::singleShot(50, this, [this]() {
            m_isSingleCommandPending = false;
            if (m_isCycleSending) {
                m_cycleSendTimer->start(m_cycleIntervalSpinBox->value());
            }
        });
    }
}

void MainWindow::onClientConnected()
{
    appendLog(QString("[%1] 客户端已连接")
             .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss")));
}

void MainWindow::onClientDisconnected()
{
    appendLog(QString("[%1] 客户端已断开")
             .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss")));
}

void MainWindow::onDataReceived(const QByteArray &data)
{
    QString hexStr = data.toHex(' ').toUpper();
    appendLog(QString("[%1] 收到数据 (%2字节): %3")
             .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"))
             .arg(data.size())
             .arg(hexStr));
}

QByteArray MainWindow::generateEdCommand()
{
    QByteArray data(78, 0x00);  // 初始化78字节，全为0
    
    // 包头 (字节0-3): 60 00 4A 00
    data[0] = 0x60;
    data[1] = 0x00;
    data[2] = 0x4A;
    data[3] = 0x00;
    
    int lineType = m_edLineComboBox->currentData().toInt();  // 2=ED2, 3=ED3
    unsigned char status = static_cast<unsigned char>(m_edOperationComboBox->currentData().toUInt());
    unsigned int entryModelCode = static_cast<unsigned int>(m_edEntryModelCodeSpinBox->value());
    unsigned int exitModelCode = static_cast<unsigned int>(m_edExitModelCodeSpinBox->value());
    
    if (lineType == 2) {
        // ED2指令
        data[10] = status;  // ED2状态 (字节10)
        
        if (status == 0x01 || status == 0x03) {
            // 入口操作，设置ED2入口车型代码 (字节26-27)
            data[26] = static_cast<char>(entryModelCode & 0xFF);  // 低字节
            data[27] = static_cast<char>((entryModelCode >> 8) & 0xFF);  // 高字节
        }
        if (status == 0x02 || status == 0x03) {
            // 出口操作，设置ED2出口车型代码 (字节28-29)
            data[28] = static_cast<char>(exitModelCode & 0xFF);  // 低字节
            data[29] = static_cast<char>((exitModelCode >> 8) & 0xFF);  // 高字节
        }
    } else if (lineType == 3) {
        // ED3指令
        data[11] = status;  // ED3状态 (字节11)
        
        if (status == 0x01 || status == 0x03) {
            // 入口操作，设置ED3入口车型代码 (字节30-31)
            data[30] = static_cast<char>(entryModelCode & 0xFF);  // 低字节
            data[31] = static_cast<char>((entryModelCode >> 8) & 0xFF);  // 高字节
        }
        if (status == 0x02 || status == 0x03) {
            // 出口操作，设置ED3出口车型代码 (字节32-33)
            data[32] = static_cast<char>(exitModelCode & 0xFF);  // 低字节
            data[33] = static_cast<char>((exitModelCode >> 8) & 0xFF);  // 高字节
        }
    }
    
    return data;
}

QByteArray MainWindow::generateAgtCommand()
{
    QByteArray data(78, 0x00);  // 初始化78字节，全为0
    
    // 包头 (字节0-3): 60 00 4A 00
    data[0] = 0x60;
    data[1] = 0x00;
    data[2] = 0x4A;
    data[3] = 0x00;
    
    int slotIndex = m_agtSlotComboBox->currentData().toInt();  // 0-5对应滑槽1-6
    unsigned char status = static_cast<unsigned char>(m_agtOperationComboBox->currentData().toUInt());
    unsigned int modelCode = static_cast<unsigned int>(m_agtModelCodeSpinBox->value());
    
    // 设置对应滑槽的状态 (字节4-9)
    data[4 + slotIndex] = status;
    
    // 设置对应滑槽的车型代码 (字节14-25，每个滑槽占2字节)
    int modelCodeIndex = 14 + slotIndex * 2;
    data[modelCodeIndex] = static_cast<char>(modelCode & 0xFF);  // 低字节
    data[modelCodeIndex + 1] = static_cast<char>((modelCode >> 8) & 0xFF);  // 高字节
    
    return data;
}

QByteArray MainWindow::generateAssemblyCommand()
{
    QByteArray data(78, 0x00);  // 初始化78字节，全为0
    
    // 包头 (字节0-3): 60 00 4A 00
    data[0] = 0x60;
    data[1] = 0x00;
    data[2] = 0x4A;
    data[3] = 0x00;
    
    unsigned char status = 0x00;
    
    if (m_assembly1CheckBox->isChecked()) {
        status |= 0x01;  // 总装1
        unsigned int modelCode = static_cast<unsigned int>(m_assembly1ModelCodeSpinBox->value());
        data[34] = static_cast<char>(modelCode & 0xFF);  // 低字节
        data[35] = static_cast<char>((modelCode >> 8) & 0xFF);  // 高字节
    }
    
    if (m_assembly2CheckBox->isChecked()) {
        status |= 0x02;  // 总装2
        unsigned int modelCode = static_cast<unsigned int>(m_assembly2ModelCodeSpinBox->value());
        data[36] = static_cast<char>(modelCode & 0xFF);  // 低字节
        data[37] = static_cast<char>((modelCode >> 8) & 0xFF);  // 高字节
    }
    
    if (m_assembly3CheckBox->isChecked()) {
        status |= 0x04;  // 总装3
        unsigned int modelCode = static_cast<unsigned int>(m_assembly3ModelCodeSpinBox->value());
        data[38] = static_cast<char>(modelCode & 0xFF);  // 低字节
        data[39] = static_cast<char>((modelCode >> 8) & 0xFF);  // 高字节
    }
    
    if (m_assemblyBackupCheckBox->isChecked()) {
        status |= 0x08;  // BACKUP
    }
    
    data[12] = status;  // 总装状态 (字节12)
    
    return data;
}

void MainWindow::appendLog(const QString &message)
{
    m_logTextEdit->append(message);
    // 自动滚动到底部
    QTextCursor cursor = m_logTextEdit->textCursor();
    cursor.movePosition(QTextCursor::End);
    m_logTextEdit->setTextCursor(cursor);
}

