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
    "bringToForeground",
    "",
    "onAddRecord",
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
      69,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       0,       // signalCount

 // slots: name, argc, parameters, tag, flags, initial metatype offsets
       1,    0,  428,    2, 0x0a,    1 /* Public */,
       3,    0,  429,    2, 0x08,    2 /* Private */,
       4,    0,  430,    2, 0x08,    3 /* Private */,
       5,    0,  431,    2, 0x08,    4 /* Private */,
       6,    0,  432,    2, 0x08,    5 /* Private */,
       7,    1,  433,    2, 0x08,    6 /* Private */,
      10,    0,  436,    2, 0x08,    8 /* Private */,
      11,    1,  437,    2, 0x08,    9 /* Private */,
      13,    2,  440,    2, 0x08,   11 /* Private */,
      16,    3,  445,    2, 0x08,   14 /* Private */,
      18,    1,  452,    2, 0x08,   18 /* Private */,
      20,    1,  455,    2, 0x08,   20 /* Private */,
      21,    0,  458,    2, 0x08,   22 /* Private */,
      22,    1,  459,    2, 0x08,   23 /* Private */,
      23,    2,  462,    2, 0x08,   25 /* Private */,
      24,    3,  467,    2, 0x08,   28 /* Private */,
      25,    1,  474,    2, 0x08,   32 /* Private */,
      26,    0,  477,    2, 0x08,   34 /* Private */,
      27,    0,  478,    2, 0x08,   35 /* Private */,
      28,    0,  479,    2, 0x08,   36 /* Private */,
      29,    2,  480,    2, 0x08,   37 /* Private */,
      32,    1,  485,    2, 0x08,   40 /* Private */,
      35,    1,  488,    2, 0x08,   42 /* Private */,
      37,    1,  491,    2, 0x08,   44 /* Private */,
      38,    0,  494,    2, 0x08,   46 /* Private */,
      39,    0,  495,    2, 0x08,   47 /* Private */,
      40,    0,  496,    2, 0x08,   48 /* Private */,
      41,    0,  497,    2, 0x08,   49 /* Private */,
      42,    0,  498,    2, 0x08,   50 /* Private */,
      43,    0,  499,    2, 0x08,   51 /* Private */,
      44,    0,  500,    2, 0x08,   52 /* Private */,
      45,    0,  501,    2, 0x08,   53 /* Private */,
      46,    0,  502,    2, 0x08,   54 /* Private */,
      47,    0,  503,    2, 0x08,   55 /* Private */,
      48,    0,  504,    2, 0x08,   56 /* Private */,
      49,    0,  505,    2, 0x08,   57 /* Private */,
      50,    2,  506,    2, 0x08,   58 /* Private */,
      54,    0,  511,    2, 0x08,   61 /* Private */,
      55,    0,  512,    2, 0x08,   62 /* Private */,
      56,    0,  513,    2, 0x08,   63 /* Private */,
      57,    0,  514,    2, 0x08,   64 /* Private */,
      58,    0,  515,    2, 0x08,   65 /* Private */,
      59,    0,  516,    2, 0x08,   66 /* Private */,
      60,    0,  517,    2, 0x08,   67 /* Private */,
      61,    1,  518,    2, 0x08,   68 /* Private */,
      62,    0,  521,    2, 0x08,   70 /* Private */,
      63,    0,  522,    2, 0x08,   71 /* Private */,
      64,    1,  523,    2, 0x08,   72 /* Private */,
      66,    1,  526,    2, 0x08,   74 /* Private */,
      68,    7,  529,    2, 0x08,   76 /* Private */,
      76,   13,  544,    2, 0x08,   84 /* Private */,
      90,    1,  571,    2, 0x08,   98 /* Private */,
      92,    0,  574,    2, 0x08,  100 /* Private */,
      93,    0,  575,    2, 0x08,  101 /* Private */,
      94,    1,  576,    2, 0x08,  102 /* Private */,
      95,    1,  579,    2, 0x08,  104 /* Private */,
      96,    1,  582,    2, 0x08,  106 /* Private */,
      97,    1,  585,    2, 0x08,  108 /* Private */,
      98,    1,  588,    2, 0x08,  110 /* Private */,
      99,    1,  591,    2, 0x08,  112 /* Private */,
     100,    1,  594,    2, 0x08,  114 /* Private */,
     101,    1,  597,    2, 0x08,  116 /* Private */,
     102,    1,  600,    2, 0x08,  118 /* Private */,
     103,    0,  603,    2, 0x08,  120 /* Private */,
     104,    0,  604,    2, 0x08,  121 /* Private */,
     105,    0,  605,    2, 0x08,  122 /* Private */,
     106,    0,  606,    2, 0x08,  123 /* Private */,
     107,    0,  607,    2, 0x08,  124 /* Private */,
     108,    0,  608,    2, 0x08,  125 /* Private */,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 8,    9,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Int,   12,
    QMetaType::Void, QMetaType::QString, QMetaType::QString,   14,   15,
    QMetaType::Void, QMetaType::QString, QMetaType::QString, QMetaType::QString,   14,   15,   17,
    QMetaType::Void, QMetaType::Int,   19,
    QMetaType::Void, 0x80000000 | 8,    9,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Int,   12,
    QMetaType::Void, QMetaType::QString, QMetaType::QString,   14,   15,
    QMetaType::Void, QMetaType::QString, QMetaType::QString, QMetaType::QString,   14,   15,   17,
    QMetaType::Void, QMetaType::Int,   19,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Int, QMetaType::Int,   30,   31,
    QMetaType::Void, 0x80000000 | 33,   34,
    QMetaType::Void, QMetaType::QString,   36,
    QMetaType::Void, 0x80000000 | 33,   34,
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
    QMetaType::Void, 0x80000000 | 51, 0x80000000 | 51,   52,   53,
    QMetaType::Bool,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Int,   31,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QByteArray,   65,
    QMetaType::Void, QMetaType::QString,   67,
    QMetaType::Void, QMetaType::UChar, QMetaType::UInt, QMetaType::UInt, QMetaType::UChar, QMetaType::UInt, QMetaType::UInt, QMetaType::QString,   69,   70,   71,   72,   73,   74,   75,
    QMetaType::Void, QMetaType::QByteArray, 0x80000000 | 78, QMetaType::UChar, QMetaType::UInt, QMetaType::UInt, QMetaType::UChar, QMetaType::UInt, QMetaType::UInt, QMetaType::UChar, QMetaType::UInt, QMetaType::UInt, QMetaType::UInt, QMetaType::QString,   77,   79,   80,   81,   82,   83,   84,   85,   86,   87,   88,   89,   75,
    QMetaType::Void, QMetaType::Bool,   91,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QByteArray,   65,
    QMetaType::Void, QMetaType::QString,   67,
    QMetaType::Void, QMetaType::Bool,   91,
    QMetaType::Void, QMetaType::Int,   31,
    QMetaType::Void, QMetaType::Int,   31,
    QMetaType::Void, QMetaType::Int,   31,
    QMetaType::Void, QMetaType::Int,   31,
    QMetaType::Void, QMetaType::Int,   31,
    QMetaType::Void, QMetaType::Int,   31,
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
        // method 'bringToForeground'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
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
        case 0: _t->bringToForeground(); break;
        case 1: _t->onAddRecord(); break;
        case 2: _t->onClearTable(); break;
        case 3: _t->onExportData(); break;
        case 4: _t->onExit(); break;
        case 5: _t->onRecordAdded((*reinterpret_cast< std::add_pointer_t<DataModel::TrayRecord>>(_a[1]))); break;
        case 6: _t->onRecordsCleared(); break;
        case 7: _t->onRecordCountChanged((*reinterpret_cast< std::add_pointer_t<int>>(_a[1]))); break;
        case 8: _t->onED2DataExited((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[2]))); break;
        case 9: _t->onED2DataExitedWithStatus((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[2])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[3]))); break;
        case 10: _t->onED2PositionDoubleClicked((*reinterpret_cast< std::add_pointer_t<int>>(_a[1]))); break;
        case 11: _t->onED3RecordAdded((*reinterpret_cast< std::add_pointer_t<DataModel::TrayRecord>>(_a[1]))); break;
        case 12: _t->onED3RecordsCleared(); break;
        case 13: _t->onED3RecordCountChanged((*reinterpret_cast< std::add_pointer_t<int>>(_a[1]))); break;
        case 14: _t->onED3DataExited((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[2]))); break;
        case 15: _t->onED3DataExitedWithStatus((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[2])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[3]))); break;
        case 16: _t->onED3PositionDoubleClicked((*reinterpret_cast< std::add_pointer_t<int>>(_a[1]))); break;
        case 17: _t->onAddModel(); break;
        case 18: _t->onClearModels(); break;
        case 19: _t->onEditModelsClicked(); break;
        case 20: _t->onModelCellChanged((*reinterpret_cast< std::add_pointer_t<int>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<int>>(_a[2]))); break;
        case 21: _t->onModelAdded((*reinterpret_cast< std::add_pointer_t<ModelManager::ModelInfo>>(_a[1]))); break;
        case 22: _t->onModelRemoved((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1]))); break;
        case 23: _t->onModelUpdated((*reinterpret_cast< std::add_pointer_t<ModelManager::ModelInfo>>(_a[1]))); break;
        case 24: _t->onModelsCleared(); break;
        case 25: _t->onConnectToServer(); break;
        case 26: _t->onDisconnectFromServer(); break;
        case 27: _t->onConnectToServerConnection(); break;
        case 28: _t->onDisconnectFromServerConnection(); break;
        case 29: _t->onSaveTcpConfig(); break;
        case 30: _t->onSaveServerConfig(); break;
        case 31: _t->onSaveDatabaseConfig(); break;
        case 32: _t->onTestDatabaseConnection(); break;
        case 33: _t->onDeleteRecordsBeforeDate(); break;
        case 34: _t->onSaveShiftSettings(); break;
        case 35: _t->loadShiftSettings(); break;
        case 36: _t->getCurrentShiftTimeRange((*reinterpret_cast< std::add_pointer_t<QDateTime&>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QDateTime&>>(_a[2]))); break;
        case 37: { bool _r = _t->getCurrentShift();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 38: _t->checkShiftChange(); break;
        case 39: _t->refreshTrayRecordsForCurrentShift(); break;
        case 40: _t->onEditWarehouseClicked(); break;
        case 41: _t->onChangePasswordClicked(); break;
        case 42: _t->onResetPasswordClicked(); break;
        case 43: _t->onHistorySearchClicked(); break;
        case 44: _t->onHistoryTableHeaderClicked((*reinterpret_cast< std::add_pointer_t<int>>(_a[1]))); break;
        case 45: _t->onTcpConnected(); break;
        case 46: _t->onTcpDisconnected(); break;
        case 47: _t->onTcpDataReceived((*reinterpret_cast< std::add_pointer_t<QByteArray>>(_a[1]))); break;
        case 48: _t->onTcpError((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1]))); break;
        case 49: _t->onTcpDataParsed((*reinterpret_cast< std::add_pointer_t<uchar>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<uint>>(_a[2])),(*reinterpret_cast< std::add_pointer_t<uint>>(_a[3])),(*reinterpret_cast< std::add_pointer_t<uchar>>(_a[4])),(*reinterpret_cast< std::add_pointer_t<uint>>(_a[5])),(*reinterpret_cast< std::add_pointer_t<uint>>(_a[6])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[7]))); break;
        case 50: _t->onNewProtocolDataParsed((*reinterpret_cast< std::add_pointer_t<QByteArray>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QList<uint>>>(_a[2])),(*reinterpret_cast< std::add_pointer_t<uchar>>(_a[3])),(*reinterpret_cast< std::add_pointer_t<uint>>(_a[4])),(*reinterpret_cast< std::add_pointer_t<uint>>(_a[5])),(*reinterpret_cast< std::add_pointer_t<uchar>>(_a[6])),(*reinterpret_cast< std::add_pointer_t<uint>>(_a[7])),(*reinterpret_cast< std::add_pointer_t<uint>>(_a[8])),(*reinterpret_cast< std::add_pointer_t<uchar>>(_a[9])),(*reinterpret_cast< std::add_pointer_t<uint>>(_a[10])),(*reinterpret_cast< std::add_pointer_t<uint>>(_a[11])),(*reinterpret_cast< std::add_pointer_t<uint>>(_a[12])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[13]))); break;
        case 51: _t->onConnectionStatusReceived((*reinterpret_cast< std::add_pointer_t<bool>>(_a[1]))); break;
        case 52: _t->onServerTcpConnected(); break;
        case 53: _t->onServerTcpDisconnected(); break;
        case 54: _t->onServerTcpDataReceived((*reinterpret_cast< std::add_pointer_t<QByteArray>>(_a[1]))); break;
        case 55: _t->onServerTcpError((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1]))); break;
        case 56: _t->onServerConnectionStatusReceived((*reinterpret_cast< std::add_pointer_t<bool>>(_a[1]))); break;
        case 57: _t->onTableHeaderClicked((*reinterpret_cast< std::add_pointer_t<int>>(_a[1]))); break;
        case 58: _t->onWarehouseTableHeaderClicked((*reinterpret_cast< std::add_pointer_t<int>>(_a[1]))); break;
        case 59: _t->onModelsTableHeaderClicked((*reinterpret_cast< std::add_pointer_t<int>>(_a[1]))); break;
        case 60: _t->onAgtSlotTableHeaderClicked((*reinterpret_cast< std::add_pointer_t<int>>(_a[1]))); break;
        case 61: _t->onAssemblyTableHeaderClicked((*reinterpret_cast< std::add_pointer_t<int>>(_a[1]))); break;
        case 62: _t->onED3TableHeaderClicked((*reinterpret_cast< std::add_pointer_t<int>>(_a[1]))); break;
        case 63: _t->onSummarySearchClicked(); break;
        case 64: _t->onSummaryFilterCleared(); break;
        case 65: _t->onReportTimerTimeout(); break;
        case 66: _t->onShiftCheckTimerTimeout(); break;
        case 67: _t->onServerHeartbeatTimerTimeout(); break;
        case 68: _t->onServerHeartbeatResponseTimerTimeout(); break;
        default: ;
        }
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        switch (_id) {
        default: *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType(); break;
        case 50:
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
        if (_id < 69)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 69;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 69)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 69;
    }
    return _id;
}
QT_WARNING_POP
