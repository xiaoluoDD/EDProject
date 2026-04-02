#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QComboBox>
#include <QSpinBox>
#include <QPushButton>
#include <QTextEdit>
#include <QLabel>
#include <QGroupBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QTabWidget>
#include <QCheckBox>
#include <QTimer>
#include <QSpinBox>
#include "tcpserver.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onStartServer();
    void onStopServer();
    void onSendEdCommand();
    void onSendAgtCommand();
    void onSendAssemblyCommand();
    void onClientConnected();
    void onClientDisconnected();
    void onDataReceived(const QByteArray &data);
    void onEdModelCodeChanged();
    void onAgtModelCodeChanged();
    void onStartCycleSend();
    void onStopCycleSend();
    void onCycleSendTimeout();

private:
    void setupUI();
    void setupConnections();
    QByteArray generateEdCommand();
    QByteArray generateAgtCommand();
    QByteArray generateAssemblyCommand();
    QByteArray generateEmptyCommand();  // 生成空指令（所有状态和车型为00）
    void appendLog(const QString &message);
    void sendCommandWithPriority(const QByteArray &command, const QString &logMessage);  // 优先发送单条指令

    Ui::MainWindow *ui;
    TcpServer *m_tcpServer;
    
    // UI组件
    QSpinBox *m_portSpinBox;
    QPushButton *m_startButton;
    QPushButton *m_stopButton;
    QLabel *m_statusLabel;
    
    // ED指令相关
    QComboBox *m_edLineComboBox;  // ED2/ED3选择
    QComboBox *m_edOperationComboBox;  // 入口/出口/同时选择
    QSpinBox *m_edEntryModelCodeSpinBox;  // ED入口车型代码
    QSpinBox *m_edExitModelCodeSpinBox;  // ED出口车型代码
    QPushButton *m_edSendButton;
    
    // AGT滑槽指令相关
    QComboBox *m_agtSlotComboBox;  // 滑槽1-6选择
    QComboBox *m_agtOperationComboBox;  // 操作类型选择
    QSpinBox *m_agtModelCodeSpinBox;  // AGT车型代码
    QPushButton *m_agtSendButton;
    
    // 总装指令相关
    QCheckBox *m_assembly1CheckBox;  // 总装1
    QCheckBox *m_assembly2CheckBox;  // 总装2
    QCheckBox *m_assembly3CheckBox;  // 总装3
    QCheckBox *m_assemblyBackupCheckBox;  // BACKUP
    QSpinBox *m_assembly1ModelCodeSpinBox;  // 总装1车型代码
    QSpinBox *m_assembly2ModelCodeSpinBox;  // 总装2车型代码
    QSpinBox *m_assembly3ModelCodeSpinBox;  // 总装3车型代码
    QPushButton *m_assemblySendButton;
    
    // 循环发送相关
    QGroupBox *m_cycleSendGroup;
    QSpinBox *m_cycleIntervalSpinBox;  // 循环间隔时间（毫秒）
    QPushButton *m_startCycleButton;
    QPushButton *m_stopCycleButton;
    QTimer *m_cycleSendTimer;
    bool m_isCycleSending;  // 是否正在循环发送
    bool m_isSingleCommandPending;  // 是否有单条指令待发送
    
    // 日志显示
    QTextEdit *m_logTextEdit;
};

#endif // MAINWINDOW_H

