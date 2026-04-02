/****************************************************************************
** Meta object code from reading C++ file 'mainwindow.h'
**
** Created by: The Qt Meta Object Compiler version 68 (Qt 6.7.3)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../mainwindow.h"
#include <QtGui/qtextcursor.h>
#include <QtCore/qmetatype.h>
#include <QtCore/QList>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'mainwindow.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 68
#error "This file was generated using the moc from 6.7.3. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

#ifndef Q_CONSTINIT
#define Q_CONSTINIT
#endif

QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
QT_WARNING_DISABLE_GCC("-Wuseless-cast")
namespace {

#ifdef QT_MOC_HAS_STRINGDATA
struct qt_meta_stringdata_CLASSMainWindowENDCLASS_t {};
constexpr auto qt_meta_stringdata_CLASSMainWindowENDCLASS = QtMocHelpers::stringData(
    "MainWindow",
    "onAddRecord",
    "",
    "onClearTable",
    "onExportData",
    "onExit",
    "onRecordAdded",
    "DataModel::TrayRecord",
    "record",
    "onRecordsCleared",
    "onRecordCountChanged",
    "count",
    "onED2DataExited",
    "modelType",
    "trayType",
    "onED2DataExitedWithStatus",
    "status",
    "onED2PositionDoubleClicked",
    "position",
    "onED3RecordAdded",
    "onED3RecordsCleared",
    "onED3RecordCountChanged",
    "onED3DataExited",
    "onED3DataExitedWithStatus",
    "onED3PositionDoubleClicked",
    "onAddModel",
    "onClearModels",
    "onEditModelsClicked",
    "onModelCellChanged",
    "row",
    "column",
    "onModelAdded",
    "ModelManager::ModelInfo",
    "model",
    "onModelRemoved",
    "code",
    "onModelUpdated",
    "onModelsCleared",
    "onConnectToServer",
    "onDisconnectFromServer",
    "onConnectToServerConnection",
    "onDisconnectFromServerConnection",
    "onSaveTcpConfig",
    "onSaveServerConfig",
    "onSaveDatabaseConfig",
    "onTestDatabaseConnection",
    "onDeleteRecordsBeforeDate",
    "onSaveShiftSettings",
    "loadShiftSettings",
    "getCurrentShiftTimeRange",
    "QDateTime&",
    "startTime",
    "endTime",
    "getCurrentShift",
    "checkShiftChange",
    "refreshTrayRecordsForCurrentShift",
    "onEditWarehouseClicked",
    "onChangePasswordClicked",
    "onResetPasswordClicked",
    "onHistorySearchClicked",
    "onHistoryTableHeaderClicked",
    "onTcpConnected",
    "onTcpDisconnected",
    "onTcpDataReceived",
    "data",
    "onTcpError",
    "error",
    "onTcpDataParsed",
    "status1",
    "value1",
    "value2",
    "status2",
    "value3",
    "value4",
    "timestamp",
    "onNewProtocolDataParsed",
    "agtSlots",
    "QList<uint>",
    "agtModelCodes",
    "ed2Status",
    "ed2EntryModelCode",
    "ed2ExitModelCode",
    "ed3Status",
    "ed3EntryModelCode",
    "ed3ExitModelCode",
    "assemblyStatus",
    "assembly1ModelCode",
    "assembly2ModelCode",
    "assembly3ModelCode",
    "onConnectionStatusReceived",
    "isConnected",
    "onServerTcpConnected",
    "onServerTcpDisconnected",
    "onServerTcpDataReceived",
    "onServerTcpError",
    "onServerConnectionStatusReceived",
    "onTableHeaderClicked",
    "onWarehouseTableHeaderClicked",
    "onModelsTableHeaderClicked",
    "onAgtSlotTableHeaderClicked",
    "onAssemblyTableHeaderClicked",
    "onED3TableHeaderClicked",
    "onSummarySearchClicked",
    "onSummaryFilterCleared",
    "onReportTimerTimeout",
    "onShiftCheckTimerTimeout",
    "onServerHeartbeatTimerTimeout",
    "onServerHeartbeatResponseTimerTimeout"
);
#else  // !QT_MOC_HAS_STRINGDATA
#error "qtmochelpers.h not found or too old."
#endif // !QT_MOC_HAS_STRINGDATA
} // unnamed namespace

Q_CONSTINIT static const uint qt_meta_data_CLASSMainWindowENDCLASS[] = {

 // content:
      12,       // revision
       0,       // classname
       0,    0, // classinfo
      68,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       0,       // signalCount

 // slots: name, argc, parameters, tag, flags, initial metatype offsets
       1,    0,  422,    2, 0x08,    1 /* Private */,
       3,    0,  423,    2, 0x08,    2 /* Private */,
       4,    0,  424,    2, 0x08,    3 /* Private */,
       5,    0,  425,    2, 0x08,    4 /* Private */,
       6,    1,  426,    2, 0x08,    5 /* Private */,
       9,    0,  429,    2, 0x08,    7 /* Private */,
      10,    1,  430,    2, 0x08,    8 /* Private */,
      12,    2,  433,    2, 0x08,   10 /* Private */,
      15,    3,  438,    2, 0x08,   13 /* Private */,
      17,    1,  445,    2, 0x08,   17 /* Private */,
      19,    1,  448,    2, 0x08,   19 /* Private */,
      20,    0,  451,    2, 0x08,   21 /* Private */,
      21,    1,  452,    2, 0x08,   22 /* Private */,
      22,    2,  455,    2, 0x08,   24 /* Private */,
      23,    3,  460,    2, 0x08,   27 /* Private */,
      24,    1,  467,    2, 0x08,   31 /* Private */,
      25,    0,  470,    2, 0x08,   33 /* Private */,
      26,    0,  471,    2, 0x08,   34 /* Private */,
      27,    0,  472,    2, 0x08,   35 /* Private */,
      28,    2,  473,    2, 0x08,   36 /* Private */,
      31,    1,  478,    2, 0x08,   39 /* Private */,
      34,    1,  481,    2, 0x08,   41 /* Private */,
      36,    1,  484,    2, 0x08,   43 /* Private */,
      37,    0,  487,    2, 0x08,   45 /* Private */,
      38,    0,  488,    2, 0x08,   46 /* Private */,
      39,    0,  489,    2, 0x08,   47 /* Private */,
      40,    0,  490,    2, 0x08,   48 /* Private */,
      41,    0,  491,    2, 0x08,   49 /* Private */,
      42,    0,  492,    2, 0x08,   50 /* Private */,
      43,    0,  493,    2, 0x08,   51 /* Private */,
      44,    0,  494,    2, 0x08,   52 /* Private */,
      45,    0,  495,    2, 0x08,   53 /* Private */,
      46,    0,  496,    2, 0x08,   54 /* Private */,
      47,    0,  497,    2, 0x08,   55 /* Private */,
      48,    0,  498,    2, 0x08,   56 /* Private */,
      49,    2,  499,    2, 0x08,   57 /* Private */,
      53,    0,  504,    2, 0x08,   60 /* Private */,
      54,    0,  505,    2, 0x08,   61 /* Private */,
      55,    0,  506,    2, 0x08,   62 /* Private */,
      56,    0,  507,    2, 0x08,   63 /* Private */,
      57,    0,  508,    2, 0x08,   64 /* Private */,
      58,    0,  509,    2, 0x08,   65 /* Private */,
      59,    0,  510,    2, 0x08,   66 /* Private */,
      60,    1,  511,    2, 0x08,   67 /* Private */,
      61,    0,  514,    2, 0x08,   69 /* Private */,
      62,    0,  515,    2, 0x08,   70 /* Private */,
      63,    1,  516,    2, 0x08,   71 /* Private */,
      65,    1,  519,    2, 0x08,   73 /* Private */,
      67,    7,  522,    2, 0x08,   75 /* Private */,
      75,   13,  537,    2, 0x08,   83 /* Private */,
      89,    1,  564,    2, 0x08,   97 /* Private */,
      91,    0,  567,    2, 0x08,   99 /* Private */,
      92,    0,  568,    2, 0x08,  100 /* Private */,
      93,    1,  569,    2, 0x08,  101 /* Private */,
      94,    1,  572,    2, 0x08,  103 /* Private */,
      95,    1,  575,    2, 0x08,  105 /* Private */,
      96,    1,  578,    2, 0x08,  107 /* Private */,
      97,    1,  581,    2, 0x08,  109 /* Private */,
      98,    1,  584,    2, 0x08,  111 /* Private */,
      99,    1,  587,    2, 0x08,  113 /* Private */,
     100,    1,  590,    2, 0x08,  115 /* Private */,
     101,    1,  593,    2, 0x08,  117 /* Private */,
     102,    0,  596,    2, 0x08,  119 /* Private */,
     103,    0,  597,    2, 0x08,  120 /* Private */,
     104,    0,  598,    2, 0x08,  121 /* Private */,
     105,    0,  599,    2, 0x08,  122 /* Private */,
     106,    0,  600,    2, 0x08,  123 /* Private */,
     107,    0,  601,    2, 0x08,  124 /* Private */,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 7,    8,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Int,   11,
    QMetaType::Void, QMetaType::QString, QMetaType::QString,   13,   14,
    QMetaType::Void, QMetaType::QString, QMetaType::QString, QMetaType::QString,   13,   14,   16,
    QMetaType::Void, QMetaType::Int,   18,
    QMetaType::Void, 0x80000000 | 7,    8,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Int,   11,
    QMetaType::Void, QMetaType::QString, QMetaType::QString,   13,   14,
    QMetaType::Void, QMetaType::QString, QMetaType::QString, QMetaType::QString,   13,   14,   16,
    QMetaType::Void, QMetaType::Int,   18,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Int, QMetaType::Int,   29,   30,
    QMetaType::Void, 0x80000000 | 32,   33,
    QMetaType::Void, QMetaType::QString,   35,
    QMetaType::Void, 0x80000000 | 32,   33,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 50, 0x80000000 | 50,   51,   52,
    QMetaType::Bool,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Int,   30,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QByteArray,   64,
    QMetaType::Void, QMetaType::QString,   66,
    QMetaType::Void, QMetaType::UChar, QMetaType::UInt, QMetaType::UInt, QMetaType::UChar, QMetaType::UInt, QMetaType::UInt, QMetaType::QString,   68,   69,   70,   71,   72,   73,   74,
    QMetaType::Void, QMetaType::QByteArray, 0x80000000 | 77, QMetaType::UChar, QMetaType::UInt, QMetaType::UInt, QMetaType::UChar, QMetaType::UInt, QMetaType::UInt, QMetaType::UChar, QMetaType::UInt, QMetaType::UInt, QMetaType::UInt, QMetaType::QString,   76,   78,   79,   80,   81,   82,   83,   84,   85,   86,   87,   88,   74,
    QMetaType::Void, QMetaType::Bool,   90,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QByteArray,   64,
    QMetaType::Void, QMetaType::QString,   66,
    QMetaType::Void, QMetaType::Bool,   90,
    QMetaType::Void, QMetaType::Int,   30,
    QMetaType::Void, QMetaType::Int,   30,
    QMetaType::Void, QMetaType::Int,   30,
    QMetaType::Void, QMetaType::Int,   30,
    QMetaType::Void, QMetaType::Int,   30,
    QMetaType::Void, QMetaType::Int,   30,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,

       0        // eod
};

Q_CONSTINIT const QMetaObject MainWindow::staticMetaObject = { {
    QMetaObject::SuperData::link<QMainWindow::staticMetaObject>(),
    qt_meta_stringdata_CLASSMainWindowENDCLASS.offsetsAndSizes,
    qt_meta_data_CLASSMainWindowENDCLASS,
    qt_static_metacall,
    nullptr,
    qt_incomplete_metaTypeArray<qt_meta_stringdata_CLASSMainWindowENDCLASS_t,
        // Q_OBJECT / Q_GADGET
        QtPrivate::TypeAndForceComplete<MainWindow, std::true_type>,
        // method 'onAddRecord'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onClearTable'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onExportData'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onExit'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onRecordAdded'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const DataModel::TrayRecord &, std::false_type>,
        // method 'onRecordsCleared'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onRecordCountChanged'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<int, std::false_type>,
        // method 'onED2DataExited'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'onED2DataExitedWithStatus'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'onED2PositionDoubleClicked'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<int, std::false_type>,
        // method 'onED3RecordAdded'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const DataModel::TrayRecord &, std::false_type>,
        // method 'onED3RecordsCleared'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onED3RecordCountChanged'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<int, std::false_type>,
        // method 'onED3DataExited'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'onED3DataExitedWithStatus'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'onED3PositionDoubleClicked'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<int, std::false_type>,
        // method 'onAddModel'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onClearModels'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onEditModelsClicked'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onModelCellChanged'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<int, std::false_type>,
        QtPrivate::TypeAndForceComplete<int, std::false_type>,
        // method 'onModelAdded'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const ModelManager::ModelInfo &, std::false_type>,
        // method 'onModelRemoved'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'onModelUpdated'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const ModelManager::ModelInfo &, std::false_type>,
        // method 'onModelsCleared'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onConnectToServer'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onDisconnectFromServer'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onConnectToServerConnection'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onDisconnectFromServerConnection'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onSaveTcpConfig'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onSaveServerConfig'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onSaveDatabaseConfig'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onTestDatabaseConnection'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onDeleteRecordsBeforeDate'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onSaveShiftSettings'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'loadShiftSettings'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'getCurrentShiftTimeRange'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<QDateTime &, std::false_type>,
        QtPrivate::TypeAndForceComplete<QDateTime &, std::false_type>,
        // method 'getCurrentShift'
        QtPrivate::TypeAndForceComplete<bool, std::false_type>,
        // method 'checkShiftChange'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'refreshTrayRecordsForCurrentShift'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onEditWarehouseClicked'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onChangePasswordClicked'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onResetPasswordClicked'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onHistorySearchClicked'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onHistoryTableHeaderClicked'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<int, std::false_type>,
        // method 'onTcpConnected'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onTcpDisconnected'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onTcpDataReceived'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QByteArray &, std::false_type>,
        // method 'onTcpError'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'onTcpDataParsed'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<unsigned char, std::false_type>,
        QtPrivate::TypeAndForceComplete<unsigned int, std::false_type>,
        QtPrivate::TypeAndForceComplete<unsigned int, std::false_type>,
        QtPrivate::TypeAndForceComplete<unsigned char, std::false_type>,
        QtPrivate::TypeAndForceComplete<unsigned int, std::false_type>,
        QtPrivate::TypeAndForceComplete<unsigned int, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'onNewProtocolDataParsed'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QByteArray &, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QList<unsigned int> &, std::false_type>,
        QtPrivate::TypeAndForceComplete<unsigned char, std::false_type>,
        QtPrivate::TypeAndForceComplete<unsigned int, std::false_type>,
        QtPrivate::TypeAndForceComplete<unsigned int, std::false_type>,
        QtPrivate::TypeAndForceComplete<unsigned char, std::false_type>,
        QtPrivate::TypeAndForceComplete<unsigned int, std::false_type>,
        QtPrivate::TypeAndForceComplete<unsigned int, std::false_type>,
        QtPrivate::TypeAndForceComplete<unsigned char, std::false_type>,
        QtPrivate::TypeAndForceComplete<unsigned int, std::false_type>,
        QtPrivate::TypeAndForceComplete<unsigned int, std::false_type>,
        QtPrivate::TypeAndForceComplete<unsigned int, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'onConnectionStatusReceived'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<bool, std::false_type>,
        // method 'onServerTcpConnected'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onServerTcpDisconnected'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onServerTcpDataReceived'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QByteArray &, std::false_type>,
        // method 'onServerTcpError'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'onServerConnectionStatusReceived'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<bool, std::false_type>,
        // method 'onTableHeaderClicked'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<int, std::false_type>,
        // method 'onWarehouseTableHeaderClicked'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<int, std::false_type>,
        // method 'onModelsTableHeaderClicked'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<int, std::false_type>,
        // method 'onAgtSlotTableHeaderClicked'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<int, std::false_type>,
        // method 'onAssemblyTableHeaderClicked'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<int, std::false_type>,
        // method 'onED3TableHeaderClicked'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<int, std::false_type>,
        // method 'onSummarySearchClicked'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onSummaryFilterCleared'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onReportTimerTimeout'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onShiftCheckTimerTimeout'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onServerHeartbeatTimerTimeout'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onServerHeartbeatResponseTimerTimeout'
        QtPrivate::TypeAndForceComplete<void, std::false_type>
    >,
    nullptr
} };

void MainWindow::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<MainWindow *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->onAddRecord(); break;
        case 1: _t->onClearTable(); break;
        case 2: _t->onExportData(); break;
        case 3: _t->onExit(); break;
        case 4: _t->onRecordAdded((*reinterpret_cast< std::add_pointer_t<DataModel::TrayRecord>>(_a[1]))); break;
        case 5: _t->onRecordsCleared(); break;
        case 6: _t->onRecordCountChanged((*reinterpret_cast< std::add_pointer_t<int>>(_a[1]))); break;
        case 7: _t->onED2DataExited((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[2]))); break;
        case 8: _t->onED2DataExitedWithStatus((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[2])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[3]))); break;
        case 9: _t->onED2PositionDoubleClicked((*reinterpret_cast< std::add_pointer_t<int>>(_a[1]))); break;
        case 10: _t->onED3RecordAdded((*reinterpret_cast< std::add_pointer_t<DataModel::TrayRecord>>(_a[1]))); break;
        case 11: _t->onED3RecordsCleared(); break;
        case 12: _t->onED3RecordCountChanged((*reinterpret_cast< std::add_pointer_t<int>>(_a[1]))); break;
        case 13: _t->onED3DataExited((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[2]))); break;
        case 14: _t->onED3DataExitedWithStatus((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[2])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[3]))); break;
        case 15: _t->onED3PositionDoubleClicked((*reinterpret_cast< std::add_pointer_t<int>>(_a[1]))); break;
        case 16: _t->onAddModel(); break;
        case 17: _t->onClearModels(); break;
        case 18: _t->onEditModelsClicked(); break;
        case 19: _t->onModelCellChanged((*reinterpret_cast< std::add_pointer_t<int>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<int>>(_a[2]))); break;
        case 20: _t->onModelAdded((*reinterpret_cast< std::add_pointer_t<ModelManager::ModelInfo>>(_a[1]))); break;
        case 21: _t->onModelRemoved((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1]))); break;
        case 22: _t->onModelUpdated((*reinterpret_cast< std::add_pointer_t<ModelManager::ModelInfo>>(_a[1]))); break;
        case 23: _t->onModelsCleared(); break;
        case 24: _t->onConnectToServer(); break;
        case 25: _t->onDisconnectFromServer(); break;
        case 26: _t->onConnectToServerConnection(); break;
        case 27: _t->onDisconnectFromServerConnection(); break;
        case 28: _t->onSaveTcpConfig(); break;
        case 29: _t->onSaveServerConfig(); break;
        case 30: _t->onSaveDatabaseConfig(); break;
        case 31: _t->onTestDatabaseConnection(); break;
        case 32: _t->onDeleteRecordsBeforeDate(); break;
        case 33: _t->onSaveShiftSettings(); break;
        case 34: _t->loadShiftSettings(); break;
        case 35: _t->getCurrentShiftTimeRange((*reinterpret_cast< std::add_pointer_t<QDateTime&>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QDateTime&>>(_a[2]))); break;
        case 36: { bool _r = _t->getCurrentShift();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 37: _t->checkShiftChange(); break;
        case 38: _t->refreshTrayRecordsForCurrentShift(); break;
        case 39: _t->onEditWarehouseClicked(); break;
        case 40: _t->onChangePasswordClicked(); break;
        case 41: _t->onResetPasswordClicked(); break;
        case 42: _t->onHistorySearchClicked(); break;
        case 43: _t->onHistoryTableHeaderClicked((*reinterpret_cast< std::add_pointer_t<int>>(_a[1]))); break;
        case 44: _t->onTcpConnected(); break;
        case 45: _t->onTcpDisconnected(); break;
        case 46: _t->onTcpDataReceived((*reinterpret_cast< std::add_pointer_t<QByteArray>>(_a[1]))); break;
        case 47: _t->onTcpError((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1]))); break;
        case 48: _t->onTcpDataParsed((*reinterpret_cast< std::add_pointer_t<uchar>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<uint>>(_a[2])),(*reinterpret_cast< std::add_pointer_t<uint>>(_a[3])),(*reinterpret_cast< std::add_pointer_t<uchar>>(_a[4])),(*reinterpret_cast< std::add_pointer_t<uint>>(_a[5])),(*reinterpret_cast< std::add_pointer_t<uint>>(_a[6])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[7]))); break;
        case 49: _t->onNewProtocolDataParsed((*reinterpret_cast< std::add_pointer_t<QByteArray>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QList<uint>>>(_a[2])),(*reinterpret_cast< std::add_pointer_t<uchar>>(_a[3])),(*reinterpret_cast< std::add_pointer_t<uint>>(_a[4])),(*reinterpret_cast< std::add_pointer_t<uint>>(_a[5])),(*reinterpret_cast< std::add_pointer_t<uchar>>(_a[6])),(*reinterpret_cast< std::add_pointer_t<uint>>(_a[7])),(*reinterpret_cast< std::add_pointer_t<uint>>(_a[8])),(*reinterpret_cast< std::add_pointer_t<uchar>>(_a[9])),(*reinterpret_cast< std::add_pointer_t<uint>>(_a[10])),(*reinterpret_cast< std::add_pointer_t<uint>>(_a[11])),(*reinterpret_cast< std::add_pointer_t<uint>>(_a[12])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[13]))); break;
        case 50: _t->onConnectionStatusReceived((*reinterpret_cast< std::add_pointer_t<bool>>(_a[1]))); break;
        case 51: _t->onServerTcpConnected(); break;
        case 52: _t->onServerTcpDisconnected(); break;
        case 53: _t->onServerTcpDataReceived((*reinterpret_cast< std::add_pointer_t<QByteArray>>(_a[1]))); break;
        case 54: _t->onServerTcpError((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1]))); break;
        case 55: _t->onServerConnectionStatusReceived((*reinterpret_cast< std::add_pointer_t<bool>>(_a[1]))); break;
        case 56: _t->onTableHeaderClicked((*reinterpret_cast< std::add_pointer_t<int>>(_a[1]))); break;
        case 57: _t->onWarehouseTableHeaderClicked((*reinterpret_cast< std::add_pointer_t<int>>(_a[1]))); break;
        case 58: _t->onModelsTableHeaderClicked((*reinterpret_cast< std::add_pointer_t<int>>(_a[1]))); break;
        case 59: _t->onAgtSlotTableHeaderClicked((*reinterpret_cast< std::add_pointer_t<int>>(_a[1]))); break;
        case 60: _t->onAssemblyTableHeaderClicked((*reinterpret_cast< std::add_pointer_t<int>>(_a[1]))); break;
        case 61: _t->onED3TableHeaderClicked((*reinterpret_cast< std::add_pointer_t<int>>(_a[1]))); break;
        case 62: _t->onSummarySearchClicked(); break;
        case 63: _t->onSummaryFilterCleared(); break;
        case 64: _t->onReportTimerTimeout(); break;
        case 65: _t->onShiftCheckTimerTimeout(); break;
        case 66: _t->onServerHeartbeatTimerTimeout(); break;
        case 67: _t->onServerHeartbeatResponseTimerTimeout(); break;
        default: ;
        }
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        switch (_id) {
        default: *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType(); break;
        case 49:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType(); break;
            case 1:
                *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType::fromType< QList<uint> >(); break;
            }
            break;
        }
    }
}

const QMetaObject *MainWindow::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *MainWindow::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_CLASSMainWindowENDCLASS.stringdata0))
        return static_cast<void*>(this);
    return QMainWindow::qt_metacast(_clname);
}

int MainWindow::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QMainWindow::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 68)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 68;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 68)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 68;
    }
    return _id;
}
QT_WARNING_POP
