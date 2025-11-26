#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTableWidgetItem>
#include <QMessageBox>
#include <QFileDialog>
#include <QTextStream>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QLabel>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QProgressBar>
#include <QMenuBar>
#include <QMenu>
#include <QStatusBar>
#include <QAction>
#include <QStringConverter>
#include <QColorDialog>
#include <QColor>
#include <QTimer>
#include "datamodel.h"
#include "ed2linewidget.h"
#include "modelmanager.h"
#include "tcpclient.h"
#include "database.h"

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
    void onAddRecord();
    void onClearTable();
    void onExportData();
    void onExit();
    void onRecordAdded(const DataModel::TrayRecord &record);
    void onRecordsCleared();
    void onRecordCountChanged(int count);
    void onED2DataExited(const QString &modelType, const QString &trayType);
    
    // ED3数据相关槽函数
    void onED3RecordAdded(const DataModel::TrayRecord &record);
    void onED3RecordsCleared();
    void onED3RecordCountChanged(int count);
    void onED3DataExited(const QString &modelType, const QString &trayType);
    void onAddModel();
    void onClearModels();
    void onColorPickerClicked();
    void onModelAdded(const ModelManager::ModelInfo &model);
    void onModelRemoved(const QString &code);
    void onModelUpdated(const ModelManager::ModelInfo &model);
    void onModelsCleared();
    void onConnectToServer();
    void onDisconnectFromServer();
    void onSaveTcpConfig();
    void onTcpConnected();
    void onTcpDisconnected();
    void onTcpDataReceived(const QByteArray &data);
    void onTcpError(const QString &error);
    void onTcpHeartbeatReceived();
    void onTcpDataParsed(unsigned char status1, unsigned int value1, unsigned int value2,
                        unsigned char status2, unsigned int value3, unsigned int value4, const QString &timestamp);

private:
    void setupUI();
    void setupConnections();
    void setupTable();
    void updateStatus();
    void addTableRow(const DataModel::TrayRecord &record);
    void addED3TableRow(const DataModel::TrayRecord &record);
    QString getOperationText(const QString &position, const QString &trayType) const;
    void exportToCSV(const QString &filename);
    void updateModelComboBox();
    void addModelTableRow(const ModelManager::ModelInfo &model);
    void removeModelTableRow(const QString &code);
    void updateModelTableRow(const ModelManager::ModelInfo &model);
    void updateConnectionStatus();
    void appendToCommunicationLog(const QString &message);
    void sendRecordToServer(const DataModel::TrayRecord &record);
    
    // 数据库相关方法
    void initializeDatabase();
    void loadDataFromDatabase();
    void saveDataToDatabase();
    void saveTrayRecordToDatabase(const DataModel::TrayRecord &record);
    void saveModelInfoToDatabase(const ModelManager::ModelInfo &model);
    void savePositionDataToDatabase();
    void loadPositionDataFromDatabase();
    void saveED3PositionDataToDatabase();
    void loadED3PositionDataFromDatabase();
    void saveTcpConfigToDatabase();
    void loadTcpConfigFromDatabase();

    // UI组件
    Ui::MainWindow *ui;
    
    // 数据模型
    DataModel *m_dataModel;      // ED2数据模型
    DataModel *m_dataModelED3;  // ED3数据模型
    
    // 车型管理器
    ModelManager *m_modelManager;
    
    // TCP客户端
    TcpClient *m_tcpClient;
    
    // 数据库
    Database *m_database;
    
    // 状态信息
    int m_totalRecords;      // ED2记录总数
    int m_totalRecordsED3;   // ED3记录总数
    
    // 颜色选择
    QString m_selectedColor;
    
    // 数据加载标志
    bool m_isLoadingData;
};

#endif // MAINWINDOW_H
