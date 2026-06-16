/********************************************************************************
** Form generated from reading UI file 'mainwindow.ui'
**
** Created by: Qt User Interface Compiler version 6.7.3
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_MAINWINDOW_H
#define UI_MAINWINDOW_H

#include <QtCore/QDate>
#include <QtCore/QVariant>
#include <QtGui/QAction>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDateEdit>
#include <QtWidgets/QDateTimeEdit>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QMainWindow>
#include <QtWidgets/QMenu>
#include <QtWidgets/QMenuBar>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QRadioButton>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QStatusBar>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QTableWidget>
#include <QtWidgets/QTimeEdit>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>
#include "ed2linewidget.h"

QT_BEGIN_NAMESPACE

class Ui_MainWindow
{
public:
    QAction *action_export;
    QAction *action_exit;
    QWidget *centralwidget;
    QVBoxLayout *verticalLayout_main;
    QTabWidget *tabWidget;
    QWidget *tab_agt_slot_records;
    QVBoxLayout *verticalLayout_agt_slot_tab;
    QGroupBox *groupBox_agt_slot_list;
    QGridLayout *gridLayout_agt_slot;
    QGroupBox *groupBox_agt_slot_full_in;
    QVBoxLayout *verticalLayout_agt_slot_full_in;
    QTableWidget *tableWidget_agt_slot_full_in;
    QGroupBox *groupBox_agt_slot_full_out;
    QVBoxLayout *verticalLayout_agt_slot_full_out;
    QTableWidget *tableWidget_agt_slot_full_out;
    QGroupBox *groupBox_agt_slot_empty_in;
    QVBoxLayout *verticalLayout_agt_slot_empty_in;
    QTableWidget *tableWidget_agt_slot_empty_in;
    QGroupBox *groupBox_agt_slot_empty_out;
    QVBoxLayout *verticalLayout_agt_slot_empty_out;
    QTableWidget *tableWidget_agt_slot_empty_out;
    QWidget *tab_data_record;
    QGridLayout *gridLayout_data_tab;
    QGroupBox *groupBox_ed2_visual;
    QVBoxLayout *verticalLayout_ed2;
    ED2LineWidget *ed2LineWidget;
    QGroupBox *groupBox_data_table;
    QHBoxLayout *horizontalLayout;
    QVBoxLayout *verticalLayout;
    QTableWidget *tableWidget_data;
    QTableWidget *tableWidget;
    QGroupBox *groupBox_ed3_visual;
    QVBoxLayout *verticalLayout_ed3;
    ED2LineWidget *ed3LineWidget;
    QGroupBox *groupBox_ed3_data_table;
    QHBoxLayout *horizontalLayout_2;
    QVBoxLayout *verticalLayout_2;
    QTableWidget *tableWidget_ed3_data;
    QTableWidget *tableWidget_2;
    QWidget *tab_warehouse_area;
    QVBoxLayout *verticalLayout_warehouse_tab;
    QGroupBox *groupBox_warehouse_list;
    QVBoxLayout *verticalLayout_warehouse_list;
    QTableWidget *tableWidget_warehouse;
    QLabel *label_warehouse_legend;
    QHBoxLayout *horizontalLayout_warehouse_button;
    QSpacerItem *horizontalSpacer_warehouse;
    QPushButton *pushButton_edit_warehouse;
    QWidget *tab_assembly_records;
    QVBoxLayout *verticalLayout_assembly_tab;
    QGroupBox *groupBox_assembly_summary;
    QVBoxLayout *verticalLayout_assembly_summary;
    QHBoxLayout *horizontalLayout_summary_filter;
    QLabel *label_summary_filter_start_time;
    QDateTimeEdit *dateTimeEdit_summary_start;
    QLabel *label_summary_filter_end_time;
    QDateTimeEdit *dateTimeEdit_summary_end;
    QLabel *label_summary_filter_model;
    QComboBox *comboBox_summary_filter_model;
    QPushButton *pushButton_summary_search;
    QPushButton *pushButton_summary_filter_clear;
    QSpacerItem *horizontalSpacer_backup;
    QCheckBox *checkBox_assembly_backup;
    QLabel *label_assembly_model;
    QComboBox *comboBox_assembly_model;
    QSpacerItem *horizontalSpacer_summary_filter;
    QHBoxLayout *horizontalLayout_assembly_summary;
    QLabel *label_summary_result;
    QHBoxLayout *horizontalLayout_assembly_main;
    QGroupBox *groupBox_assembly_list;
    QVBoxLayout *verticalLayout_assembly_list;
    QTableWidget *tableWidget_assembly;
    QGroupBox *groupBox_assembly_pickup;
    QVBoxLayout *verticalLayout_assembly_pickup;
    QHBoxLayout *horizontalLayout_pickup_shift;
    QSpacerItem *horizontalSpacer_pickup_shift;
    QPushButton *pushButton_pickup_shift_toggle;
    QTableWidget *tableWidget_assembly_pickup;
    QWidget *tab_model_management;
    QVBoxLayout *verticalLayout_model_tab;
    QGroupBox *groupBox_add_model;
    QVBoxLayout *verticalLayout_add;
    QHBoxLayout *horizontalLayout_add;
    QLabel *label_model_code;
    QLineEdit *lineEdit_model_code;
    QLabel *label_model_name;
    QLineEdit *lineEdit_model_name;
    QLabel *label_model_quantity;
    QSpinBox *spinBox_model_quantity;
    QPushButton *pushButton_add_model;
    QGroupBox *groupBox_model_list;
    QVBoxLayout *verticalLayout_list;
    QHBoxLayout *horizontalLayout_control;
    QPushButton *pushButton_clear_models;
    QPushButton *pushButton_refresh;
    QPushButton *pushButton_edit_models;
    QSpacerItem *horizontalSpacer;
    QTableWidget *tableWidget_models;
    QWidget *tab_history_records;
    QHBoxLayout *horizontalLayout_history;
    QGroupBox *groupBox_history_list;
    QVBoxLayout *verticalLayout_history_list;
    QHBoxLayout *horizontalLayout_history_type;
    QRadioButton *radioButton_agt_slot_history;
    QRadioButton *radioButton_ed_data_history;
    QRadioButton *radioButton_assembly_history;
    QSpacerItem *horizontalSpacer_history_type;
    QLabel *label_history_start_time;
    QDateTimeEdit *dateTimeEdit_history_start;
    QLabel *label_history_end_time;
    QDateTimeEdit *dateTimeEdit_history_end;
    QPushButton *pushButton_history_search;
    QTableWidget *tableWidget_history_records;
    QGroupBox *groupBox_statistics;
    QVBoxLayout *verticalLayout_statistics;
    QTableWidget *tableWidget_statistics;
    QWidget *tab_system_settings;
    QVBoxLayout *verticalLayout_settings_tab;
    QGroupBox *groupBox_tcp_settings;
    QVBoxLayout *verticalLayout_tcp;
    QHBoxLayout *horizontalLayout_tcp_config;
    QLabel *label_server_ip;
    QLineEdit *lineEdit_server_ip;
    QLabel *label_server_port;
    QSpinBox *spinBox_server_port;
    QPushButton *pushButton_connect;
    QPushButton *pushButton_disconnect;
    QHBoxLayout *horizontalLayout_connection_status;
    QLabel *label_connection_status;
    QSpacerItem *horizontalSpacer_status;
    QLabel *label_last_heartbeat;
    QHBoxLayout *horizontalLayout_tcp_save;
    QSpacerItem *horizontalSpacer_tcp_save;
    QPushButton *pushButton_save_tcp_config;
    QGroupBox *groupBox_server_settings;
    QVBoxLayout *verticalLayout_server;
    QHBoxLayout *horizontalLayout_server_config;
    QLabel *label_server_ip_address;
    QLineEdit *lineEdit_server_ip_address;
    QLabel *label_server_port_number;
    QSpinBox *spinBox_server_port_number;
    QPushButton *pushButton_connect_server;
    QPushButton *pushButton_disconnect_server;
    QHBoxLayout *horizontalLayout_server_connection_status;
    QLabel *label_server_connection_status;
    QSpacerItem *horizontalSpacer_server_status;
    QHBoxLayout *horizontalLayout_server_save;
    QSpacerItem *horizontalSpacer_server_save;
    QPushButton *pushButton_save_server_config;
    QGroupBox *groupBox_database_settings;
    QVBoxLayout *verticalLayout_database;
    QGridLayout *gridLayout_database;
    QLabel *label_db_host;
    QLineEdit *lineEdit_db_host;
    QLabel *label_db_port;
    QSpinBox *spinBox_db_port;
    QLabel *label_db_name;
    QLineEdit *lineEdit_db_name;
    QLabel *label_db_user;
    QLineEdit *lineEdit_db_user;
    QLabel *label_db_password;
    QLineEdit *lineEdit_db_password;
    QHBoxLayout *horizontalLayout_database_save;
    QSpacerItem *horizontalSpacer_database_save;
    QPushButton *pushButton_save_database_config;
    QPushButton *pushButton_test_database_connection;
    QLabel *label_database_hint;
    QHBoxLayout *horizontalLayout_delete_and_shift;
    QGroupBox *groupBox_delete_records;
    QVBoxLayout *verticalLayout_delete_records;
    QHBoxLayout *horizontalLayout_delete_date;
    QLabel *label_delete_date;
    QDateEdit *dateEdit_delete_date;
    QSpacerItem *horizontalSpacer_delete;
    QPushButton *pushButton_delete_records;
    QLabel *label_delete_hint;
    QGroupBox *groupBox_shift_settings;
    QVBoxLayout *verticalLayout_shift_settings;
    QHBoxLayout *horizontalLayout_day_shift;
    QLabel *label_day_shift;
    QTimeEdit *timeEdit_day_shift_start;
    QLabel *label_day_shift_to;
    QTimeEdit *timeEdit_day_shift_end;
    QHBoxLayout *horizontalLayout_night_shift;
    QLabel *label_night_shift;
    QTimeEdit *timeEdit_night_shift_start;
    QLabel *label_night_shift_to;
    QTimeEdit *timeEdit_night_shift_end;
    QPushButton *pushButton_save_shift_settings;
    QGroupBox *groupBox_password_settings;
    QVBoxLayout *verticalLayout_password_settings;
    QHBoxLayout *horizontalLayout_password;
    QLabel *label_old_password;
    QLineEdit *lineEdit_old_password;
    QLabel *label_new_password;
    QLineEdit *lineEdit_new_password;
    QLabel *label_confirm_password;
    QLineEdit *lineEdit_confirm_password;
    QPushButton *pushButton_change_password;
    QPushButton *pushButton_reset_password;
    QLabel *label_password_hint;
    QMenuBar *menubar;
    QMenu *menu_file;
    QStatusBar *statusbar;

    void setupUi(QMainWindow *MainWindow)
    {
        if (MainWindow->objectName().isEmpty())
            MainWindow->setObjectName("MainWindow");
        MainWindow->resize(1200, 900);
        action_export = new QAction(MainWindow);
        action_export->setObjectName("action_export");
        action_exit = new QAction(MainWindow);
        action_exit->setObjectName("action_exit");
        centralwidget = new QWidget(MainWindow);
        centralwidget->setObjectName("centralwidget");
        verticalLayout_main = new QVBoxLayout(centralwidget);
        verticalLayout_main->setObjectName("verticalLayout_main");
        tabWidget = new QTabWidget(centralwidget);
        tabWidget->setObjectName("tabWidget");
        tab_agt_slot_records = new QWidget();
        tab_agt_slot_records->setObjectName("tab_agt_slot_records");
        verticalLayout_agt_slot_tab = new QVBoxLayout(tab_agt_slot_records);
        verticalLayout_agt_slot_tab->setObjectName("verticalLayout_agt_slot_tab");
        groupBox_agt_slot_list = new QGroupBox(tab_agt_slot_records);
        groupBox_agt_slot_list->setObjectName("groupBox_agt_slot_list");
        gridLayout_agt_slot = new QGridLayout(groupBox_agt_slot_list);
        gridLayout_agt_slot->setObjectName("gridLayout_agt_slot");
        groupBox_agt_slot_full_in = new QGroupBox(groupBox_agt_slot_list);
        groupBox_agt_slot_full_in->setObjectName("groupBox_agt_slot_full_in");
        verticalLayout_agt_slot_full_in = new QVBoxLayout(groupBox_agt_slot_full_in);
        verticalLayout_agt_slot_full_in->setObjectName("verticalLayout_agt_slot_full_in");
        tableWidget_agt_slot_full_in = new QTableWidget(groupBox_agt_slot_full_in);
        if (tableWidget_agt_slot_full_in->columnCount() < 4)
            tableWidget_agt_slot_full_in->setColumnCount(4);
        QTableWidgetItem *__qtablewidgetitem = new QTableWidgetItem();
        tableWidget_agt_slot_full_in->setHorizontalHeaderItem(0, __qtablewidgetitem);
        QTableWidgetItem *__qtablewidgetitem1 = new QTableWidgetItem();
        tableWidget_agt_slot_full_in->setHorizontalHeaderItem(1, __qtablewidgetitem1);
        QTableWidgetItem *__qtablewidgetitem2 = new QTableWidgetItem();
        tableWidget_agt_slot_full_in->setHorizontalHeaderItem(2, __qtablewidgetitem2);
        QTableWidgetItem *__qtablewidgetitem3 = new QTableWidgetItem();
        tableWidget_agt_slot_full_in->setHorizontalHeaderItem(3, __qtablewidgetitem3);
        tableWidget_agt_slot_full_in->setObjectName("tableWidget_agt_slot_full_in");
        tableWidget_agt_slot_full_in->setAlternatingRowColors(true);
        tableWidget_agt_slot_full_in->setSelectionBehavior(QAbstractItemView::SelectionBehavior::SelectRows);
        tableWidget_agt_slot_full_in->setSortingEnabled(true);
        tableWidget_agt_slot_full_in->horizontalHeader()->setStretchLastSection(true);

        verticalLayout_agt_slot_full_in->addWidget(tableWidget_agt_slot_full_in);


        gridLayout_agt_slot->addWidget(groupBox_agt_slot_full_in, 0, 0, 1, 1);

        groupBox_agt_slot_full_out = new QGroupBox(groupBox_agt_slot_list);
        groupBox_agt_slot_full_out->setObjectName("groupBox_agt_slot_full_out");
        verticalLayout_agt_slot_full_out = new QVBoxLayout(groupBox_agt_slot_full_out);
        verticalLayout_agt_slot_full_out->setObjectName("verticalLayout_agt_slot_full_out");
        tableWidget_agt_slot_full_out = new QTableWidget(groupBox_agt_slot_full_out);
        if (tableWidget_agt_slot_full_out->columnCount() < 4)
            tableWidget_agt_slot_full_out->setColumnCount(4);
        QTableWidgetItem *__qtablewidgetitem4 = new QTableWidgetItem();
        tableWidget_agt_slot_full_out->setHorizontalHeaderItem(0, __qtablewidgetitem4);
        QTableWidgetItem *__qtablewidgetitem5 = new QTableWidgetItem();
        tableWidget_agt_slot_full_out->setHorizontalHeaderItem(1, __qtablewidgetitem5);
        QTableWidgetItem *__qtablewidgetitem6 = new QTableWidgetItem();
        tableWidget_agt_slot_full_out->setHorizontalHeaderItem(2, __qtablewidgetitem6);
        QTableWidgetItem *__qtablewidgetitem7 = new QTableWidgetItem();
        tableWidget_agt_slot_full_out->setHorizontalHeaderItem(3, __qtablewidgetitem7);
        tableWidget_agt_slot_full_out->setObjectName("tableWidget_agt_slot_full_out");
        tableWidget_agt_slot_full_out->setAlternatingRowColors(true);
        tableWidget_agt_slot_full_out->setSelectionBehavior(QAbstractItemView::SelectionBehavior::SelectRows);
        tableWidget_agt_slot_full_out->setSortingEnabled(true);
        tableWidget_agt_slot_full_out->horizontalHeader()->setStretchLastSection(true);

        verticalLayout_agt_slot_full_out->addWidget(tableWidget_agt_slot_full_out);


        gridLayout_agt_slot->addWidget(groupBox_agt_slot_full_out, 0, 1, 1, 1);

        groupBox_agt_slot_empty_in = new QGroupBox(groupBox_agt_slot_list);
        groupBox_agt_slot_empty_in->setObjectName("groupBox_agt_slot_empty_in");
        verticalLayout_agt_slot_empty_in = new QVBoxLayout(groupBox_agt_slot_empty_in);
        verticalLayout_agt_slot_empty_in->setObjectName("verticalLayout_agt_slot_empty_in");
        tableWidget_agt_slot_empty_in = new QTableWidget(groupBox_agt_slot_empty_in);
        if (tableWidget_agt_slot_empty_in->columnCount() < 4)
            tableWidget_agt_slot_empty_in->setColumnCount(4);
        QTableWidgetItem *__qtablewidgetitem8 = new QTableWidgetItem();
        tableWidget_agt_slot_empty_in->setHorizontalHeaderItem(0, __qtablewidgetitem8);
        QTableWidgetItem *__qtablewidgetitem9 = new QTableWidgetItem();
        tableWidget_agt_slot_empty_in->setHorizontalHeaderItem(1, __qtablewidgetitem9);
        QTableWidgetItem *__qtablewidgetitem10 = new QTableWidgetItem();
        tableWidget_agt_slot_empty_in->setHorizontalHeaderItem(2, __qtablewidgetitem10);
        QTableWidgetItem *__qtablewidgetitem11 = new QTableWidgetItem();
        tableWidget_agt_slot_empty_in->setHorizontalHeaderItem(3, __qtablewidgetitem11);
        tableWidget_agt_slot_empty_in->setObjectName("tableWidget_agt_slot_empty_in");
        tableWidget_agt_slot_empty_in->setAlternatingRowColors(true);
        tableWidget_agt_slot_empty_in->setSelectionBehavior(QAbstractItemView::SelectionBehavior::SelectRows);
        tableWidget_agt_slot_empty_in->setSortingEnabled(true);
        tableWidget_agt_slot_empty_in->horizontalHeader()->setStretchLastSection(true);

        verticalLayout_agt_slot_empty_in->addWidget(tableWidget_agt_slot_empty_in);


        gridLayout_agt_slot->addWidget(groupBox_agt_slot_empty_in, 1, 0, 1, 1);

        groupBox_agt_slot_empty_out = new QGroupBox(groupBox_agt_slot_list);
        groupBox_agt_slot_empty_out->setObjectName("groupBox_agt_slot_empty_out");
        verticalLayout_agt_slot_empty_out = new QVBoxLayout(groupBox_agt_slot_empty_out);
        verticalLayout_agt_slot_empty_out->setObjectName("verticalLayout_agt_slot_empty_out");
        tableWidget_agt_slot_empty_out = new QTableWidget(groupBox_agt_slot_empty_out);
        if (tableWidget_agt_slot_empty_out->columnCount() < 4)
            tableWidget_agt_slot_empty_out->setColumnCount(4);
        QTableWidgetItem *__qtablewidgetitem12 = new QTableWidgetItem();
        tableWidget_agt_slot_empty_out->setHorizontalHeaderItem(0, __qtablewidgetitem12);
        QTableWidgetItem *__qtablewidgetitem13 = new QTableWidgetItem();
        tableWidget_agt_slot_empty_out->setHorizontalHeaderItem(1, __qtablewidgetitem13);
        QTableWidgetItem *__qtablewidgetitem14 = new QTableWidgetItem();
        tableWidget_agt_slot_empty_out->setHorizontalHeaderItem(2, __qtablewidgetitem14);
        QTableWidgetItem *__qtablewidgetitem15 = new QTableWidgetItem();
        tableWidget_agt_slot_empty_out->setHorizontalHeaderItem(3, __qtablewidgetitem15);
        tableWidget_agt_slot_empty_out->setObjectName("tableWidget_agt_slot_empty_out");
        tableWidget_agt_slot_empty_out->setAlternatingRowColors(true);
        tableWidget_agt_slot_empty_out->setSelectionBehavior(QAbstractItemView::SelectionBehavior::SelectRows);
        tableWidget_agt_slot_empty_out->setSortingEnabled(true);
        tableWidget_agt_slot_empty_out->horizontalHeader()->setStretchLastSection(true);

        verticalLayout_agt_slot_empty_out->addWidget(tableWidget_agt_slot_empty_out);


        gridLayout_agt_slot->addWidget(groupBox_agt_slot_empty_out, 1, 1, 1, 1);


        verticalLayout_agt_slot_tab->addWidget(groupBox_agt_slot_list);

        tabWidget->addTab(tab_agt_slot_records, QString());
        tab_data_record = new QWidget();
        tab_data_record->setObjectName("tab_data_record");
        gridLayout_data_tab = new QGridLayout(tab_data_record);
        gridLayout_data_tab->setSpacing(5);
        gridLayout_data_tab->setObjectName("gridLayout_data_tab");
        groupBox_ed2_visual = new QGroupBox(tab_data_record);
        groupBox_ed2_visual->setObjectName("groupBox_ed2_visual");
        groupBox_ed2_visual->setMinimumSize(QSize(0, 0));
        verticalLayout_ed2 = new QVBoxLayout(groupBox_ed2_visual);
        verticalLayout_ed2->setObjectName("verticalLayout_ed2");
        ed2LineWidget = new ED2LineWidget(groupBox_ed2_visual);
        ed2LineWidget->setObjectName("ed2LineWidget");
        ed2LineWidget->setMinimumSize(QSize(0, 200));
        ed2LineWidget->setMaximumSize(QSize(16777215, 250));

        verticalLayout_ed2->addWidget(ed2LineWidget);


        gridLayout_data_tab->addWidget(groupBox_ed2_visual, 0, 0, 1, 1);

        groupBox_data_table = new QGroupBox(tab_data_record);
        groupBox_data_table->setObjectName("groupBox_data_table");
        groupBox_data_table->setMinimumSize(QSize(0, 0));
        horizontalLayout = new QHBoxLayout(groupBox_data_table);
        horizontalLayout->setObjectName("horizontalLayout");
        verticalLayout = new QVBoxLayout();
        verticalLayout->setSpacing(0);
        verticalLayout->setObjectName("verticalLayout");
        tableWidget_data = new QTableWidget(groupBox_data_table);
        if (tableWidget_data->columnCount() < 5)
            tableWidget_data->setColumnCount(5);
        QTableWidgetItem *__qtablewidgetitem16 = new QTableWidgetItem();
        tableWidget_data->setHorizontalHeaderItem(0, __qtablewidgetitem16);
        QTableWidgetItem *__qtablewidgetitem17 = new QTableWidgetItem();
        tableWidget_data->setHorizontalHeaderItem(1, __qtablewidgetitem17);
        QTableWidgetItem *__qtablewidgetitem18 = new QTableWidgetItem();
        tableWidget_data->setHorizontalHeaderItem(2, __qtablewidgetitem18);
        QTableWidgetItem *__qtablewidgetitem19 = new QTableWidgetItem();
        tableWidget_data->setHorizontalHeaderItem(3, __qtablewidgetitem19);
        QTableWidgetItem *__qtablewidgetitem20 = new QTableWidgetItem();
        tableWidget_data->setHorizontalHeaderItem(4, __qtablewidgetitem20);
        tableWidget_data->setObjectName("tableWidget_data");
        tableWidget_data->setAlternatingRowColors(true);
        tableWidget_data->setSelectionBehavior(QAbstractItemView::SelectionBehavior::SelectRows);
        tableWidget_data->setSortingEnabled(true);
        tableWidget_data->horizontalHeader()->setStretchLastSection(true);

        verticalLayout->addWidget(tableWidget_data);

        tableWidget = new QTableWidget(groupBox_data_table);
        if (tableWidget->columnCount() < 4)
            tableWidget->setColumnCount(4);
        QTableWidgetItem *__qtablewidgetitem21 = new QTableWidgetItem();
        tableWidget->setHorizontalHeaderItem(0, __qtablewidgetitem21);
        QTableWidgetItem *__qtablewidgetitem22 = new QTableWidgetItem();
        tableWidget->setHorizontalHeaderItem(1, __qtablewidgetitem22);
        QTableWidgetItem *__qtablewidgetitem23 = new QTableWidgetItem();
        tableWidget->setHorizontalHeaderItem(2, __qtablewidgetitem23);
        QTableWidgetItem *__qtablewidgetitem24 = new QTableWidgetItem();
        tableWidget->setHorizontalHeaderItem(3, __qtablewidgetitem24);
        tableWidget->setObjectName("tableWidget");

        verticalLayout->addWidget(tableWidget);

        verticalLayout->setStretch(0, 6);
        verticalLayout->setStretch(1, 4);

        horizontalLayout->addLayout(verticalLayout);


        gridLayout_data_tab->addWidget(groupBox_data_table, 0, 1, 1, 1);

        groupBox_ed3_visual = new QGroupBox(tab_data_record);
        groupBox_ed3_visual->setObjectName("groupBox_ed3_visual");
        groupBox_ed3_visual->setMinimumSize(QSize(0, 0));
        verticalLayout_ed3 = new QVBoxLayout(groupBox_ed3_visual);
        verticalLayout_ed3->setObjectName("verticalLayout_ed3");
        ed3LineWidget = new ED2LineWidget(groupBox_ed3_visual);
        ed3LineWidget->setObjectName("ed3LineWidget");
        ed3LineWidget->setMinimumSize(QSize(0, 200));
        ed3LineWidget->setMaximumSize(QSize(16777215, 250));

        verticalLayout_ed3->addWidget(ed3LineWidget);


        gridLayout_data_tab->addWidget(groupBox_ed3_visual, 1, 0, 1, 1);

        groupBox_ed3_data_table = new QGroupBox(tab_data_record);
        groupBox_ed3_data_table->setObjectName("groupBox_ed3_data_table");
        groupBox_ed3_data_table->setMinimumSize(QSize(0, 0));
        horizontalLayout_2 = new QHBoxLayout(groupBox_ed3_data_table);
        horizontalLayout_2->setObjectName("horizontalLayout_2");
        verticalLayout_2 = new QVBoxLayout();
        verticalLayout_2->setSpacing(0);
        verticalLayout_2->setObjectName("verticalLayout_2");
        tableWidget_ed3_data = new QTableWidget(groupBox_ed3_data_table);
        if (tableWidget_ed3_data->columnCount() < 5)
            tableWidget_ed3_data->setColumnCount(5);
        QTableWidgetItem *__qtablewidgetitem25 = new QTableWidgetItem();
        tableWidget_ed3_data->setHorizontalHeaderItem(0, __qtablewidgetitem25);
        QTableWidgetItem *__qtablewidgetitem26 = new QTableWidgetItem();
        tableWidget_ed3_data->setHorizontalHeaderItem(1, __qtablewidgetitem26);
        QTableWidgetItem *__qtablewidgetitem27 = new QTableWidgetItem();
        tableWidget_ed3_data->setHorizontalHeaderItem(2, __qtablewidgetitem27);
        QTableWidgetItem *__qtablewidgetitem28 = new QTableWidgetItem();
        tableWidget_ed3_data->setHorizontalHeaderItem(3, __qtablewidgetitem28);
        QTableWidgetItem *__qtablewidgetitem29 = new QTableWidgetItem();
        tableWidget_ed3_data->setHorizontalHeaderItem(4, __qtablewidgetitem29);
        tableWidget_ed3_data->setObjectName("tableWidget_ed3_data");
        tableWidget_ed3_data->setAlternatingRowColors(true);
        tableWidget_ed3_data->setSelectionBehavior(QAbstractItemView::SelectionBehavior::SelectRows);
        tableWidget_ed3_data->setSortingEnabled(true);
        tableWidget_ed3_data->horizontalHeader()->setStretchLastSection(true);

        verticalLayout_2->addWidget(tableWidget_ed3_data);

        tableWidget_2 = new QTableWidget(groupBox_ed3_data_table);
        if (tableWidget_2->columnCount() < 4)
            tableWidget_2->setColumnCount(4);
        QTableWidgetItem *__qtablewidgetitem30 = new QTableWidgetItem();
        tableWidget_2->setHorizontalHeaderItem(0, __qtablewidgetitem30);
        QTableWidgetItem *__qtablewidgetitem31 = new QTableWidgetItem();
        tableWidget_2->setHorizontalHeaderItem(1, __qtablewidgetitem31);
        QTableWidgetItem *__qtablewidgetitem32 = new QTableWidgetItem();
        tableWidget_2->setHorizontalHeaderItem(2, __qtablewidgetitem32);
        QTableWidgetItem *__qtablewidgetitem33 = new QTableWidgetItem();
        tableWidget_2->setHorizontalHeaderItem(3, __qtablewidgetitem33);
        tableWidget_2->setObjectName("tableWidget_2");

        verticalLayout_2->addWidget(tableWidget_2);

        verticalLayout_2->setStretch(0, 6);
        verticalLayout_2->setStretch(1, 4);

        horizontalLayout_2->addLayout(verticalLayout_2);


        gridLayout_data_tab->addWidget(groupBox_ed3_data_table, 1, 1, 1, 1);

        tabWidget->addTab(tab_data_record, QString());
        tab_warehouse_area = new QWidget();
        tab_warehouse_area->setObjectName("tab_warehouse_area");
        verticalLayout_warehouse_tab = new QVBoxLayout(tab_warehouse_area);
        verticalLayout_warehouse_tab->setObjectName("verticalLayout_warehouse_tab");
        groupBox_warehouse_list = new QGroupBox(tab_warehouse_area);
        groupBox_warehouse_list->setObjectName("groupBox_warehouse_list");
        verticalLayout_warehouse_list = new QVBoxLayout(groupBox_warehouse_list);
        verticalLayout_warehouse_list->setObjectName("verticalLayout_warehouse_list");
        tableWidget_warehouse = new QTableWidget(groupBox_warehouse_list);
        if (tableWidget_warehouse->columnCount() < 10)
            tableWidget_warehouse->setColumnCount(10);
        QTableWidgetItem *__qtablewidgetitem34 = new QTableWidgetItem();
        tableWidget_warehouse->setHorizontalHeaderItem(0, __qtablewidgetitem34);
        QTableWidgetItem *__qtablewidgetitem35 = new QTableWidgetItem();
        tableWidget_warehouse->setHorizontalHeaderItem(1, __qtablewidgetitem35);
        QTableWidgetItem *__qtablewidgetitem36 = new QTableWidgetItem();
        tableWidget_warehouse->setHorizontalHeaderItem(2, __qtablewidgetitem36);
        QTableWidgetItem *__qtablewidgetitem37 = new QTableWidgetItem();
        tableWidget_warehouse->setHorizontalHeaderItem(3, __qtablewidgetitem37);
        QTableWidgetItem *__qtablewidgetitem38 = new QTableWidgetItem();
        tableWidget_warehouse->setHorizontalHeaderItem(4, __qtablewidgetitem38);
        QTableWidgetItem *__qtablewidgetitem39 = new QTableWidgetItem();
        tableWidget_warehouse->setHorizontalHeaderItem(5, __qtablewidgetitem39);
        QTableWidgetItem *__qtablewidgetitem40 = new QTableWidgetItem();
        tableWidget_warehouse->setHorizontalHeaderItem(6, __qtablewidgetitem40);
        QTableWidgetItem *__qtablewidgetitem41 = new QTableWidgetItem();
        tableWidget_warehouse->setHorizontalHeaderItem(7, __qtablewidgetitem41);
        QTableWidgetItem *__qtablewidgetitem42 = new QTableWidgetItem();
        tableWidget_warehouse->setHorizontalHeaderItem(8, __qtablewidgetitem42);
        QTableWidgetItem *__qtablewidgetitem43 = new QTableWidgetItem();
        tableWidget_warehouse->setHorizontalHeaderItem(9, __qtablewidgetitem43);
        tableWidget_warehouse->setObjectName("tableWidget_warehouse");
        tableWidget_warehouse->setAlternatingRowColors(true);
        tableWidget_warehouse->setSelectionBehavior(QAbstractItemView::SelectionBehavior::SelectRows);
        tableWidget_warehouse->setSortingEnabled(true);
        tableWidget_warehouse->horizontalHeader()->setStretchLastSection(true);

        verticalLayout_warehouse_list->addWidget(tableWidget_warehouse);


        verticalLayout_warehouse_tab->addWidget(groupBox_warehouse_list);

        label_warehouse_legend = new QLabel(tab_warehouse_area);
        label_warehouse_legend->setObjectName("label_warehouse_legend");

        verticalLayout_warehouse_tab->addWidget(label_warehouse_legend);

        horizontalLayout_warehouse_button = new QHBoxLayout();
        horizontalLayout_warehouse_button->setObjectName("horizontalLayout_warehouse_button");
        horizontalSpacer_warehouse = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout_warehouse_button->addItem(horizontalSpacer_warehouse);

        pushButton_edit_warehouse = new QPushButton(tab_warehouse_area);
        pushButton_edit_warehouse->setObjectName("pushButton_edit_warehouse");

        horizontalLayout_warehouse_button->addWidget(pushButton_edit_warehouse);


        verticalLayout_warehouse_tab->addLayout(horizontalLayout_warehouse_button);

        tabWidget->addTab(tab_warehouse_area, QString());
        tab_assembly_records = new QWidget();
        tab_assembly_records->setObjectName("tab_assembly_records");
        verticalLayout_assembly_tab = new QVBoxLayout(tab_assembly_records);
        verticalLayout_assembly_tab->setObjectName("verticalLayout_assembly_tab");
        groupBox_assembly_summary = new QGroupBox(tab_assembly_records);
        groupBox_assembly_summary->setObjectName("groupBox_assembly_summary");
        groupBox_assembly_summary->setVisible(false);
        verticalLayout_assembly_summary = new QVBoxLayout(groupBox_assembly_summary);
        verticalLayout_assembly_summary->setObjectName("verticalLayout_assembly_summary");
        horizontalLayout_summary_filter = new QHBoxLayout();
        horizontalLayout_summary_filter->setObjectName("horizontalLayout_summary_filter");
        label_summary_filter_start_time = new QLabel(groupBox_assembly_summary);
        label_summary_filter_start_time->setObjectName("label_summary_filter_start_time");

        horizontalLayout_summary_filter->addWidget(label_summary_filter_start_time);

        dateTimeEdit_summary_start = new QDateTimeEdit(groupBox_assembly_summary);
        dateTimeEdit_summary_start->setObjectName("dateTimeEdit_summary_start");
        dateTimeEdit_summary_start->setCalendarPopup(true);

        horizontalLayout_summary_filter->addWidget(dateTimeEdit_summary_start);

        label_summary_filter_end_time = new QLabel(groupBox_assembly_summary);
        label_summary_filter_end_time->setObjectName("label_summary_filter_end_time");

        horizontalLayout_summary_filter->addWidget(label_summary_filter_end_time);

        dateTimeEdit_summary_end = new QDateTimeEdit(groupBox_assembly_summary);
        dateTimeEdit_summary_end->setObjectName("dateTimeEdit_summary_end");
        dateTimeEdit_summary_end->setCalendarPopup(true);

        horizontalLayout_summary_filter->addWidget(dateTimeEdit_summary_end);

        label_summary_filter_model = new QLabel(groupBox_assembly_summary);
        label_summary_filter_model->setObjectName("label_summary_filter_model");

        horizontalLayout_summary_filter->addWidget(label_summary_filter_model);

        comboBox_summary_filter_model = new QComboBox(groupBox_assembly_summary);
        comboBox_summary_filter_model->setObjectName("comboBox_summary_filter_model");
        comboBox_summary_filter_model->setMinimumSize(QSize(200, 0));
        comboBox_summary_filter_model->setEditable(false);

        horizontalLayout_summary_filter->addWidget(comboBox_summary_filter_model);

        pushButton_summary_search = new QPushButton(groupBox_assembly_summary);
        pushButton_summary_search->setObjectName("pushButton_summary_search");

        horizontalLayout_summary_filter->addWidget(pushButton_summary_search);

        pushButton_summary_filter_clear = new QPushButton(groupBox_assembly_summary);
        pushButton_summary_filter_clear->setObjectName("pushButton_summary_filter_clear");

        horizontalLayout_summary_filter->addWidget(pushButton_summary_filter_clear);

        horizontalSpacer_backup = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout_summary_filter->addItem(horizontalSpacer_backup);

        checkBox_assembly_backup = new QCheckBox(groupBox_assembly_summary);
        checkBox_assembly_backup->setObjectName("checkBox_assembly_backup");
        checkBox_assembly_backup->setVisible(false);

        horizontalLayout_summary_filter->addWidget(checkBox_assembly_backup);

        label_assembly_model = new QLabel(groupBox_assembly_summary);
        label_assembly_model->setObjectName("label_assembly_model");
        label_assembly_model->setVisible(false);

        horizontalLayout_summary_filter->addWidget(label_assembly_model);

        comboBox_assembly_model = new QComboBox(groupBox_assembly_summary);
        comboBox_assembly_model->setObjectName("comboBox_assembly_model");
        comboBox_assembly_model->setMinimumSize(QSize(150, 0));
        comboBox_assembly_model->setEditable(false);
        comboBox_assembly_model->setVisible(false);

        horizontalLayout_summary_filter->addWidget(comboBox_assembly_model);

        horizontalSpacer_summary_filter = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout_summary_filter->addItem(horizontalSpacer_summary_filter);


        verticalLayout_assembly_summary->addLayout(horizontalLayout_summary_filter);

        horizontalLayout_assembly_summary = new QHBoxLayout();
        horizontalLayout_assembly_summary->setObjectName("horizontalLayout_assembly_summary");
        label_summary_result = new QLabel(groupBox_assembly_summary);
        label_summary_result->setObjectName("label_summary_result");

        horizontalLayout_assembly_summary->addWidget(label_summary_result);


        verticalLayout_assembly_summary->addLayout(horizontalLayout_assembly_summary);


        verticalLayout_assembly_tab->addWidget(groupBox_assembly_summary);

        horizontalLayout_assembly_main = new QHBoxLayout();
        horizontalLayout_assembly_main->setObjectName("horizontalLayout_assembly_main");
        groupBox_assembly_list = new QGroupBox(tab_assembly_records);
        groupBox_assembly_list->setObjectName("groupBox_assembly_list");
        verticalLayout_assembly_list = new QVBoxLayout(groupBox_assembly_list);
        verticalLayout_assembly_list->setObjectName("verticalLayout_assembly_list");
        tableWidget_assembly = new QTableWidget(groupBox_assembly_list);
        if (tableWidget_assembly->columnCount() < 3)
            tableWidget_assembly->setColumnCount(3);
        QTableWidgetItem *__qtablewidgetitem44 = new QTableWidgetItem();
        tableWidget_assembly->setHorizontalHeaderItem(0, __qtablewidgetitem44);
        QTableWidgetItem *__qtablewidgetitem45 = new QTableWidgetItem();
        tableWidget_assembly->setHorizontalHeaderItem(1, __qtablewidgetitem45);
        QTableWidgetItem *__qtablewidgetitem46 = new QTableWidgetItem();
        tableWidget_assembly->setHorizontalHeaderItem(2, __qtablewidgetitem46);
        tableWidget_assembly->setObjectName("tableWidget_assembly");
        tableWidget_assembly->setAlternatingRowColors(true);
        tableWidget_assembly->setSelectionBehavior(QAbstractItemView::SelectionBehavior::SelectRows);
        tableWidget_assembly->setSortingEnabled(true);
        tableWidget_assembly->horizontalHeader()->setStretchLastSection(true);

        verticalLayout_assembly_list->addWidget(tableWidget_assembly);


        horizontalLayout_assembly_main->addWidget(groupBox_assembly_list);

        groupBox_assembly_pickup = new QGroupBox(tab_assembly_records);
        groupBox_assembly_pickup->setObjectName("groupBox_assembly_pickup");
        verticalLayout_assembly_pickup = new QVBoxLayout(groupBox_assembly_pickup);
        verticalLayout_assembly_pickup->setObjectName("verticalLayout_assembly_pickup");
        horizontalLayout_pickup_shift = new QHBoxLayout();
        horizontalLayout_pickup_shift->setObjectName("horizontalLayout_pickup_shift");
        horizontalSpacer_pickup_shift = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout_pickup_shift->addItem(horizontalSpacer_pickup_shift);

        pushButton_pickup_shift_toggle = new QPushButton(groupBox_assembly_pickup);
        pushButton_pickup_shift_toggle->setObjectName("pushButton_pickup_shift_toggle");
        pushButton_pickup_shift_toggle->setCheckable(true);
        pushButton_pickup_shift_toggle->setChecked(true);
        pushButton_pickup_shift_toggle->setVisible(false);

        horizontalLayout_pickup_shift->addWidget(pushButton_pickup_shift_toggle);


        verticalLayout_assembly_pickup->addLayout(horizontalLayout_pickup_shift);

        tableWidget_assembly_pickup = new QTableWidget(groupBox_assembly_pickup);
        if (tableWidget_assembly_pickup->columnCount() < 3)
            tableWidget_assembly_pickup->setColumnCount(3);
        QTableWidgetItem *__qtablewidgetitem47 = new QTableWidgetItem();
        tableWidget_assembly_pickup->setHorizontalHeaderItem(0, __qtablewidgetitem47);
        QTableWidgetItem *__qtablewidgetitem48 = new QTableWidgetItem();
        tableWidget_assembly_pickup->setHorizontalHeaderItem(1, __qtablewidgetitem48);
        QTableWidgetItem *__qtablewidgetitem49 = new QTableWidgetItem();
        tableWidget_assembly_pickup->setHorizontalHeaderItem(2, __qtablewidgetitem49);
        tableWidget_assembly_pickup->setObjectName("tableWidget_assembly_pickup");
        tableWidget_assembly_pickup->setAlternatingRowColors(true);
        tableWidget_assembly_pickup->setSelectionBehavior(QAbstractItemView::SelectionBehavior::SelectRows);
        tableWidget_assembly_pickup->setSortingEnabled(true);
        tableWidget_assembly_pickup->horizontalHeader()->setStretchLastSection(true);

        verticalLayout_assembly_pickup->addWidget(tableWidget_assembly_pickup);


        horizontalLayout_assembly_main->addWidget(groupBox_assembly_pickup);


        verticalLayout_assembly_tab->addLayout(horizontalLayout_assembly_main);

        tabWidget->addTab(tab_assembly_records, QString());
        tab_model_management = new QWidget();
        tab_model_management->setObjectName("tab_model_management");
        verticalLayout_model_tab = new QVBoxLayout(tab_model_management);
        verticalLayout_model_tab->setObjectName("verticalLayout_model_tab");
        groupBox_add_model = new QGroupBox(tab_model_management);
        groupBox_add_model->setObjectName("groupBox_add_model");
        verticalLayout_add = new QVBoxLayout(groupBox_add_model);
        verticalLayout_add->setObjectName("verticalLayout_add");
        horizontalLayout_add = new QHBoxLayout();
        horizontalLayout_add->setObjectName("horizontalLayout_add");
        label_model_code = new QLabel(groupBox_add_model);
        label_model_code->setObjectName("label_model_code");

        horizontalLayout_add->addWidget(label_model_code);

        lineEdit_model_code = new QLineEdit(groupBox_add_model);
        lineEdit_model_code->setObjectName("lineEdit_model_code");

        horizontalLayout_add->addWidget(lineEdit_model_code);

        label_model_name = new QLabel(groupBox_add_model);
        label_model_name->setObjectName("label_model_name");

        horizontalLayout_add->addWidget(label_model_name);

        lineEdit_model_name = new QLineEdit(groupBox_add_model);
        lineEdit_model_name->setObjectName("lineEdit_model_name");

        horizontalLayout_add->addWidget(lineEdit_model_name);

        label_model_quantity = new QLabel(groupBox_add_model);
        label_model_quantity->setObjectName("label_model_quantity");

        horizontalLayout_add->addWidget(label_model_quantity);

        spinBox_model_quantity = new QSpinBox(groupBox_add_model);
        spinBox_model_quantity->setObjectName("spinBox_model_quantity");
        spinBox_model_quantity->setMinimum(1);
        spinBox_model_quantity->setMaximum(9999);
        spinBox_model_quantity->setValue(1);
        spinBox_model_quantity->setMinimumSize(QSize(80, 0));

        horizontalLayout_add->addWidget(spinBox_model_quantity);

        pushButton_add_model = new QPushButton(groupBox_add_model);
        pushButton_add_model->setObjectName("pushButton_add_model");

        horizontalLayout_add->addWidget(pushButton_add_model);


        verticalLayout_add->addLayout(horizontalLayout_add);


        verticalLayout_model_tab->addWidget(groupBox_add_model);

        groupBox_model_list = new QGroupBox(tab_model_management);
        groupBox_model_list->setObjectName("groupBox_model_list");
        verticalLayout_list = new QVBoxLayout(groupBox_model_list);
        verticalLayout_list->setObjectName("verticalLayout_list");
        horizontalLayout_control = new QHBoxLayout();
        horizontalLayout_control->setObjectName("horizontalLayout_control");
        pushButton_clear_models = new QPushButton(groupBox_model_list);
        pushButton_clear_models->setObjectName("pushButton_clear_models");

        horizontalLayout_control->addWidget(pushButton_clear_models);

        pushButton_refresh = new QPushButton(groupBox_model_list);
        pushButton_refresh->setObjectName("pushButton_refresh");

        horizontalLayout_control->addWidget(pushButton_refresh);

        pushButton_edit_models = new QPushButton(groupBox_model_list);
        pushButton_edit_models->setObjectName("pushButton_edit_models");

        horizontalLayout_control->addWidget(pushButton_edit_models);

        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout_control->addItem(horizontalSpacer);


        verticalLayout_list->addLayout(horizontalLayout_control);

        tableWidget_models = new QTableWidget(groupBox_model_list);
        if (tableWidget_models->columnCount() < 4)
            tableWidget_models->setColumnCount(4);
        QTableWidgetItem *__qtablewidgetitem50 = new QTableWidgetItem();
        tableWidget_models->setHorizontalHeaderItem(0, __qtablewidgetitem50);
        QTableWidgetItem *__qtablewidgetitem51 = new QTableWidgetItem();
        tableWidget_models->setHorizontalHeaderItem(1, __qtablewidgetitem51);
        QTableWidgetItem *__qtablewidgetitem52 = new QTableWidgetItem();
        tableWidget_models->setHorizontalHeaderItem(2, __qtablewidgetitem52);
        QTableWidgetItem *__qtablewidgetitem53 = new QTableWidgetItem();
        tableWidget_models->setHorizontalHeaderItem(3, __qtablewidgetitem53);
        tableWidget_models->setObjectName("tableWidget_models");
        tableWidget_models->setAlternatingRowColors(true);
        tableWidget_models->setSelectionBehavior(QAbstractItemView::SelectionBehavior::SelectRows);
        tableWidget_models->setSortingEnabled(true);
        tableWidget_models->horizontalHeader()->setStretchLastSection(true);

        verticalLayout_list->addWidget(tableWidget_models);


        verticalLayout_model_tab->addWidget(groupBox_model_list);

        tabWidget->addTab(tab_model_management, QString());
        tab_history_records = new QWidget();
        tab_history_records->setObjectName("tab_history_records");
        horizontalLayout_history = new QHBoxLayout(tab_history_records);
        horizontalLayout_history->setObjectName("horizontalLayout_history");
        groupBox_history_list = new QGroupBox(tab_history_records);
        groupBox_history_list->setObjectName("groupBox_history_list");
        verticalLayout_history_list = new QVBoxLayout(groupBox_history_list);
        verticalLayout_history_list->setObjectName("verticalLayout_history_list");
        horizontalLayout_history_type = new QHBoxLayout();
        horizontalLayout_history_type->setObjectName("horizontalLayout_history_type");
        radioButton_agt_slot_history = new QRadioButton(groupBox_history_list);
        radioButton_agt_slot_history->setObjectName("radioButton_agt_slot_history");
        radioButton_agt_slot_history->setChecked(true);

        horizontalLayout_history_type->addWidget(radioButton_agt_slot_history);

        radioButton_ed_data_history = new QRadioButton(groupBox_history_list);
        radioButton_ed_data_history->setObjectName("radioButton_ed_data_history");

        horizontalLayout_history_type->addWidget(radioButton_ed_data_history);

        radioButton_assembly_history = new QRadioButton(groupBox_history_list);
        radioButton_assembly_history->setObjectName("radioButton_assembly_history");

        horizontalLayout_history_type->addWidget(radioButton_assembly_history);

        horizontalSpacer_history_type = new QSpacerItem(20, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout_history_type->addItem(horizontalSpacer_history_type);

        label_history_start_time = new QLabel(groupBox_history_list);
        label_history_start_time->setObjectName("label_history_start_time");

        horizontalLayout_history_type->addWidget(label_history_start_time);

        dateTimeEdit_history_start = new QDateTimeEdit(groupBox_history_list);
        dateTimeEdit_history_start->setObjectName("dateTimeEdit_history_start");
        dateTimeEdit_history_start->setCalendarPopup(true);
        dateTimeEdit_history_start->setMinimumSize(QSize(180, 0));

        horizontalLayout_history_type->addWidget(dateTimeEdit_history_start);

        label_history_end_time = new QLabel(groupBox_history_list);
        label_history_end_time->setObjectName("label_history_end_time");

        horizontalLayout_history_type->addWidget(label_history_end_time);

        dateTimeEdit_history_end = new QDateTimeEdit(groupBox_history_list);
        dateTimeEdit_history_end->setObjectName("dateTimeEdit_history_end");
        dateTimeEdit_history_end->setCalendarPopup(true);
        dateTimeEdit_history_end->setMinimumSize(QSize(180, 0));

        horizontalLayout_history_type->addWidget(dateTimeEdit_history_end);

        pushButton_history_search = new QPushButton(groupBox_history_list);
        pushButton_history_search->setObjectName("pushButton_history_search");

        horizontalLayout_history_type->addWidget(pushButton_history_search);


        verticalLayout_history_list->addLayout(horizontalLayout_history_type);

        tableWidget_history_records = new QTableWidget(groupBox_history_list);
        tableWidget_history_records->setObjectName("tableWidget_history_records");
        tableWidget_history_records->setAlternatingRowColors(true);
        tableWidget_history_records->setSelectionBehavior(QAbstractItemView::SelectionBehavior::SelectRows);
        tableWidget_history_records->setSortingEnabled(false);
        tableWidget_history_records->horizontalHeader()->setStretchLastSection(true);

        verticalLayout_history_list->addWidget(tableWidget_history_records);


        horizontalLayout_history->addWidget(groupBox_history_list);

        groupBox_statistics = new QGroupBox(tab_history_records);
        groupBox_statistics->setObjectName("groupBox_statistics");
        verticalLayout_statistics = new QVBoxLayout(groupBox_statistics);
        verticalLayout_statistics->setObjectName("verticalLayout_statistics");
        tableWidget_statistics = new QTableWidget(groupBox_statistics);
        if (tableWidget_statistics->columnCount() < 3)
            tableWidget_statistics->setColumnCount(3);
        QTableWidgetItem *__qtablewidgetitem54 = new QTableWidgetItem();
        tableWidget_statistics->setHorizontalHeaderItem(0, __qtablewidgetitem54);
        QTableWidgetItem *__qtablewidgetitem55 = new QTableWidgetItem();
        tableWidget_statistics->setHorizontalHeaderItem(1, __qtablewidgetitem55);
        QTableWidgetItem *__qtablewidgetitem56 = new QTableWidgetItem();
        tableWidget_statistics->setHorizontalHeaderItem(2, __qtablewidgetitem56);
        tableWidget_statistics->setObjectName("tableWidget_statistics");
        tableWidget_statistics->setAlternatingRowColors(true);
        tableWidget_statistics->setSelectionBehavior(QAbstractItemView::SelectionBehavior::SelectRows);
        tableWidget_statistics->setSortingEnabled(false);
        tableWidget_statistics->horizontalHeader()->setStretchLastSection(true);

        verticalLayout_statistics->addWidget(tableWidget_statistics);


        horizontalLayout_history->addWidget(groupBox_statistics);

        tabWidget->addTab(tab_history_records, QString());
        tab_system_settings = new QWidget();
        tab_system_settings->setObjectName("tab_system_settings");
        verticalLayout_settings_tab = new QVBoxLayout(tab_system_settings);
        verticalLayout_settings_tab->setObjectName("verticalLayout_settings_tab");
        groupBox_tcp_settings = new QGroupBox(tab_system_settings);
        groupBox_tcp_settings->setObjectName("groupBox_tcp_settings");
        verticalLayout_tcp = new QVBoxLayout(groupBox_tcp_settings);
        verticalLayout_tcp->setObjectName("verticalLayout_tcp");
        horizontalLayout_tcp_config = new QHBoxLayout();
        horizontalLayout_tcp_config->setObjectName("horizontalLayout_tcp_config");
        label_server_ip = new QLabel(groupBox_tcp_settings);
        label_server_ip->setObjectName("label_server_ip");

        horizontalLayout_tcp_config->addWidget(label_server_ip);

        lineEdit_server_ip = new QLineEdit(groupBox_tcp_settings);
        lineEdit_server_ip->setObjectName("lineEdit_server_ip");

        horizontalLayout_tcp_config->addWidget(lineEdit_server_ip);

        label_server_port = new QLabel(groupBox_tcp_settings);
        label_server_port->setObjectName("label_server_port");

        horizontalLayout_tcp_config->addWidget(label_server_port);

        spinBox_server_port = new QSpinBox(groupBox_tcp_settings);
        spinBox_server_port->setObjectName("spinBox_server_port");
        spinBox_server_port->setMinimum(1);
        spinBox_server_port->setMaximum(65535);
        spinBox_server_port->setValue(8080);
        spinBox_server_port->setMinimumSize(QSize(80, 0));

        horizontalLayout_tcp_config->addWidget(spinBox_server_port);

        pushButton_connect = new QPushButton(groupBox_tcp_settings);
        pushButton_connect->setObjectName("pushButton_connect");

        horizontalLayout_tcp_config->addWidget(pushButton_connect);

        pushButton_disconnect = new QPushButton(groupBox_tcp_settings);
        pushButton_disconnect->setObjectName("pushButton_disconnect");
        pushButton_disconnect->setEnabled(false);

        horizontalLayout_tcp_config->addWidget(pushButton_disconnect);


        verticalLayout_tcp->addLayout(horizontalLayout_tcp_config);

        horizontalLayout_connection_status = new QHBoxLayout();
        horizontalLayout_connection_status->setObjectName("horizontalLayout_connection_status");
        label_connection_status = new QLabel(groupBox_tcp_settings);
        label_connection_status->setObjectName("label_connection_status");

        horizontalLayout_connection_status->addWidget(label_connection_status);

        horizontalSpacer_status = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout_connection_status->addItem(horizontalSpacer_status);

        label_last_heartbeat = new QLabel(groupBox_tcp_settings);
        label_last_heartbeat->setObjectName("label_last_heartbeat");

        horizontalLayout_connection_status->addWidget(label_last_heartbeat);


        verticalLayout_tcp->addLayout(horizontalLayout_connection_status);

        horizontalLayout_tcp_save = new QHBoxLayout();
        horizontalLayout_tcp_save->setObjectName("horizontalLayout_tcp_save");
        horizontalSpacer_tcp_save = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout_tcp_save->addItem(horizontalSpacer_tcp_save);

        pushButton_save_tcp_config = new QPushButton(groupBox_tcp_settings);
        pushButton_save_tcp_config->setObjectName("pushButton_save_tcp_config");

        horizontalLayout_tcp_save->addWidget(pushButton_save_tcp_config);


        verticalLayout_tcp->addLayout(horizontalLayout_tcp_save);


        verticalLayout_settings_tab->addWidget(groupBox_tcp_settings);

        groupBox_server_settings = new QGroupBox(tab_system_settings);
        groupBox_server_settings->setObjectName("groupBox_server_settings");
        verticalLayout_server = new QVBoxLayout(groupBox_server_settings);
        verticalLayout_server->setObjectName("verticalLayout_server");
        horizontalLayout_server_config = new QHBoxLayout();
        horizontalLayout_server_config->setObjectName("horizontalLayout_server_config");
        label_server_ip_address = new QLabel(groupBox_server_settings);
        label_server_ip_address->setObjectName("label_server_ip_address");

        horizontalLayout_server_config->addWidget(label_server_ip_address);

        lineEdit_server_ip_address = new QLineEdit(groupBox_server_settings);
        lineEdit_server_ip_address->setObjectName("lineEdit_server_ip_address");

        horizontalLayout_server_config->addWidget(lineEdit_server_ip_address);

        label_server_port_number = new QLabel(groupBox_server_settings);
        label_server_port_number->setObjectName("label_server_port_number");

        horizontalLayout_server_config->addWidget(label_server_port_number);

        spinBox_server_port_number = new QSpinBox(groupBox_server_settings);
        spinBox_server_port_number->setObjectName("spinBox_server_port_number");
        spinBox_server_port_number->setMinimum(1);
        spinBox_server_port_number->setMaximum(65535);
        spinBox_server_port_number->setValue(8080);
        spinBox_server_port_number->setMinimumSize(QSize(80, 0));

        horizontalLayout_server_config->addWidget(spinBox_server_port_number);

        pushButton_connect_server = new QPushButton(groupBox_server_settings);
        pushButton_connect_server->setObjectName("pushButton_connect_server");

        horizontalLayout_server_config->addWidget(pushButton_connect_server);

        pushButton_disconnect_server = new QPushButton(groupBox_server_settings);
        pushButton_disconnect_server->setObjectName("pushButton_disconnect_server");
        pushButton_disconnect_server->setEnabled(false);

        horizontalLayout_server_config->addWidget(pushButton_disconnect_server);


        verticalLayout_server->addLayout(horizontalLayout_server_config);

        horizontalLayout_server_connection_status = new QHBoxLayout();
        horizontalLayout_server_connection_status->setObjectName("horizontalLayout_server_connection_status");
        label_server_connection_status = new QLabel(groupBox_server_settings);
        label_server_connection_status->setObjectName("label_server_connection_status");

        horizontalLayout_server_connection_status->addWidget(label_server_connection_status);

        horizontalSpacer_server_status = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout_server_connection_status->addItem(horizontalSpacer_server_status);


        verticalLayout_server->addLayout(horizontalLayout_server_connection_status);

        horizontalLayout_server_save = new QHBoxLayout();
        horizontalLayout_server_save->setObjectName("horizontalLayout_server_save");
        horizontalSpacer_server_save = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout_server_save->addItem(horizontalSpacer_server_save);

        pushButton_save_server_config = new QPushButton(groupBox_server_settings);
        pushButton_save_server_config->setObjectName("pushButton_save_server_config");

        horizontalLayout_server_save->addWidget(pushButton_save_server_config);


        verticalLayout_server->addLayout(horizontalLayout_server_save);


        verticalLayout_settings_tab->addWidget(groupBox_server_settings);

        groupBox_database_settings = new QGroupBox(tab_system_settings);
        groupBox_database_settings->setObjectName("groupBox_database_settings");
        verticalLayout_database = new QVBoxLayout(groupBox_database_settings);
        verticalLayout_database->setObjectName("verticalLayout_database");
        gridLayout_database = new QGridLayout();
        gridLayout_database->setObjectName("gridLayout_database");
        label_db_host = new QLabel(groupBox_database_settings);
        label_db_host->setObjectName("label_db_host");

        gridLayout_database->addWidget(label_db_host, 0, 0, 1, 1);

        lineEdit_db_host = new QLineEdit(groupBox_database_settings);
        lineEdit_db_host->setObjectName("lineEdit_db_host");

        gridLayout_database->addWidget(lineEdit_db_host, 0, 1, 1, 1);

        label_db_port = new QLabel(groupBox_database_settings);
        label_db_port->setObjectName("label_db_port");

        gridLayout_database->addWidget(label_db_port, 0, 2, 1, 1);

        spinBox_db_port = new QSpinBox(groupBox_database_settings);
        spinBox_db_port->setObjectName("spinBox_db_port");
        spinBox_db_port->setMinimum(1);
        spinBox_db_port->setMaximum(65535);
        spinBox_db_port->setValue(3306);
        spinBox_db_port->setMinimumSize(QSize(80, 0));

        gridLayout_database->addWidget(spinBox_db_port, 0, 3, 1, 1);

        label_db_name = new QLabel(groupBox_database_settings);
        label_db_name->setObjectName("label_db_name");

        gridLayout_database->addWidget(label_db_name, 1, 0, 1, 1);

        lineEdit_db_name = new QLineEdit(groupBox_database_settings);
        lineEdit_db_name->setObjectName("lineEdit_db_name");

        gridLayout_database->addWidget(lineEdit_db_name, 1, 1, 1, 3);

        label_db_user = new QLabel(groupBox_database_settings);
        label_db_user->setObjectName("label_db_user");

        gridLayout_database->addWidget(label_db_user, 2, 0, 1, 1);

        lineEdit_db_user = new QLineEdit(groupBox_database_settings);
        lineEdit_db_user->setObjectName("lineEdit_db_user");

        gridLayout_database->addWidget(lineEdit_db_user, 2, 1, 1, 3);

        label_db_password = new QLabel(groupBox_database_settings);
        label_db_password->setObjectName("label_db_password");

        gridLayout_database->addWidget(label_db_password, 3, 0, 1, 1);

        lineEdit_db_password = new QLineEdit(groupBox_database_settings);
        lineEdit_db_password->setObjectName("lineEdit_db_password");
        lineEdit_db_password->setEchoMode(QLineEdit::EchoMode::Password);

        gridLayout_database->addWidget(lineEdit_db_password, 3, 1, 1, 3);


        verticalLayout_database->addLayout(gridLayout_database);

        horizontalLayout_database_save = new QHBoxLayout();
        horizontalLayout_database_save->setObjectName("horizontalLayout_database_save");
        horizontalSpacer_database_save = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout_database_save->addItem(horizontalSpacer_database_save);

        pushButton_save_database_config = new QPushButton(groupBox_database_settings);
        pushButton_save_database_config->setObjectName("pushButton_save_database_config");

        horizontalLayout_database_save->addWidget(pushButton_save_database_config);

        pushButton_test_database_connection = new QPushButton(groupBox_database_settings);
        pushButton_test_database_connection->setObjectName("pushButton_test_database_connection");

        horizontalLayout_database_save->addWidget(pushButton_test_database_connection);


        verticalLayout_database->addLayout(horizontalLayout_database_save);

        label_database_hint = new QLabel(groupBox_database_settings);
        label_database_hint->setObjectName("label_database_hint");
        label_database_hint->setWordWrap(true);

        verticalLayout_database->addWidget(label_database_hint);


        verticalLayout_settings_tab->addWidget(groupBox_database_settings);

        horizontalLayout_delete_and_shift = new QHBoxLayout();
        horizontalLayout_delete_and_shift->setObjectName("horizontalLayout_delete_and_shift");
        groupBox_delete_records = new QGroupBox(tab_system_settings);
        groupBox_delete_records->setObjectName("groupBox_delete_records");
        groupBox_delete_records->setVisible(false);
        verticalLayout_delete_records = new QVBoxLayout(groupBox_delete_records);
        verticalLayout_delete_records->setObjectName("verticalLayout_delete_records");
        horizontalLayout_delete_date = new QHBoxLayout();
        horizontalLayout_delete_date->setObjectName("horizontalLayout_delete_date");
        label_delete_date = new QLabel(groupBox_delete_records);
        label_delete_date->setObjectName("label_delete_date");

        horizontalLayout_delete_date->addWidget(label_delete_date);

        dateEdit_delete_date = new QDateEdit(groupBox_delete_records);
        dateEdit_delete_date->setObjectName("dateEdit_delete_date");
        dateEdit_delete_date->setCalendarPopup(true);
        dateEdit_delete_date->setDate(QDate(2025, 1, 1));

        horizontalLayout_delete_date->addWidget(dateEdit_delete_date);

        horizontalSpacer_delete = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout_delete_date->addItem(horizontalSpacer_delete);

        pushButton_delete_records = new QPushButton(groupBox_delete_records);
        pushButton_delete_records->setObjectName("pushButton_delete_records");

        horizontalLayout_delete_date->addWidget(pushButton_delete_records);


        verticalLayout_delete_records->addLayout(horizontalLayout_delete_date);

        label_delete_hint = new QLabel(groupBox_delete_records);
        label_delete_hint->setObjectName("label_delete_hint");
        label_delete_hint->setWordWrap(true);

        verticalLayout_delete_records->addWidget(label_delete_hint);


        horizontalLayout_delete_and_shift->addWidget(groupBox_delete_records);

        groupBox_shift_settings = new QGroupBox(tab_system_settings);
        groupBox_shift_settings->setObjectName("groupBox_shift_settings");
        verticalLayout_shift_settings = new QVBoxLayout(groupBox_shift_settings);
        verticalLayout_shift_settings->setObjectName("verticalLayout_shift_settings");
        horizontalLayout_day_shift = new QHBoxLayout();
        horizontalLayout_day_shift->setObjectName("horizontalLayout_day_shift");
        label_day_shift = new QLabel(groupBox_shift_settings);
        label_day_shift->setObjectName("label_day_shift");

        horizontalLayout_day_shift->addWidget(label_day_shift);

        timeEdit_day_shift_start = new QTimeEdit(groupBox_shift_settings);
        timeEdit_day_shift_start->setObjectName("timeEdit_day_shift_start");
        timeEdit_day_shift_start->setTime(QTime(7, 15, 0));

        horizontalLayout_day_shift->addWidget(timeEdit_day_shift_start);

        label_day_shift_to = new QLabel(groupBox_shift_settings);
        label_day_shift_to->setObjectName("label_day_shift_to");

        horizontalLayout_day_shift->addWidget(label_day_shift_to);

        timeEdit_day_shift_end = new QTimeEdit(groupBox_shift_settings);
        timeEdit_day_shift_end->setObjectName("timeEdit_day_shift_end");
        timeEdit_day_shift_end->setTime(QTime(17, 30, 0));

        horizontalLayout_day_shift->addWidget(timeEdit_day_shift_end);


        verticalLayout_shift_settings->addLayout(horizontalLayout_day_shift);

        horizontalLayout_night_shift = new QHBoxLayout();
        horizontalLayout_night_shift->setObjectName("horizontalLayout_night_shift");
        label_night_shift = new QLabel(groupBox_shift_settings);
        label_night_shift->setObjectName("label_night_shift");

        horizontalLayout_night_shift->addWidget(label_night_shift);

        timeEdit_night_shift_start = new QTimeEdit(groupBox_shift_settings);
        timeEdit_night_shift_start->setObjectName("timeEdit_night_shift_start");
        timeEdit_night_shift_start->setTime(QTime(17, 30, 0));

        horizontalLayout_night_shift->addWidget(timeEdit_night_shift_start);

        label_night_shift_to = new QLabel(groupBox_shift_settings);
        label_night_shift_to->setObjectName("label_night_shift_to");

        horizontalLayout_night_shift->addWidget(label_night_shift_to);

        timeEdit_night_shift_end = new QTimeEdit(groupBox_shift_settings);
        timeEdit_night_shift_end->setObjectName("timeEdit_night_shift_end");
        timeEdit_night_shift_end->setTime(QTime(7, 15, 0));

        horizontalLayout_night_shift->addWidget(timeEdit_night_shift_end);


        verticalLayout_shift_settings->addLayout(horizontalLayout_night_shift);

        pushButton_save_shift_settings = new QPushButton(groupBox_shift_settings);
        pushButton_save_shift_settings->setObjectName("pushButton_save_shift_settings");

        verticalLayout_shift_settings->addWidget(pushButton_save_shift_settings);


        horizontalLayout_delete_and_shift->addWidget(groupBox_shift_settings);


        verticalLayout_settings_tab->addLayout(horizontalLayout_delete_and_shift);

        groupBox_password_settings = new QGroupBox(tab_system_settings);
        groupBox_password_settings->setObjectName("groupBox_password_settings");
        verticalLayout_password_settings = new QVBoxLayout(groupBox_password_settings);
        verticalLayout_password_settings->setObjectName("verticalLayout_password_settings");
        horizontalLayout_password = new QHBoxLayout();
        horizontalLayout_password->setObjectName("horizontalLayout_password");
        label_old_password = new QLabel(groupBox_password_settings);
        label_old_password->setObjectName("label_old_password");

        horizontalLayout_password->addWidget(label_old_password);

        lineEdit_old_password = new QLineEdit(groupBox_password_settings);
        lineEdit_old_password->setObjectName("lineEdit_old_password");
        lineEdit_old_password->setEchoMode(QLineEdit::EchoMode::Password);

        horizontalLayout_password->addWidget(lineEdit_old_password);

        label_new_password = new QLabel(groupBox_password_settings);
        label_new_password->setObjectName("label_new_password");

        horizontalLayout_password->addWidget(label_new_password);

        lineEdit_new_password = new QLineEdit(groupBox_password_settings);
        lineEdit_new_password->setObjectName("lineEdit_new_password");
        lineEdit_new_password->setEchoMode(QLineEdit::EchoMode::Password);

        horizontalLayout_password->addWidget(lineEdit_new_password);

        label_confirm_password = new QLabel(groupBox_password_settings);
        label_confirm_password->setObjectName("label_confirm_password");

        horizontalLayout_password->addWidget(label_confirm_password);

        lineEdit_confirm_password = new QLineEdit(groupBox_password_settings);
        lineEdit_confirm_password->setObjectName("lineEdit_confirm_password");
        lineEdit_confirm_password->setEchoMode(QLineEdit::EchoMode::Password);

        horizontalLayout_password->addWidget(lineEdit_confirm_password);

        pushButton_change_password = new QPushButton(groupBox_password_settings);
        pushButton_change_password->setObjectName("pushButton_change_password");

        horizontalLayout_password->addWidget(pushButton_change_password);

        pushButton_reset_password = new QPushButton(groupBox_password_settings);
        pushButton_reset_password->setObjectName("pushButton_reset_password");

        horizontalLayout_password->addWidget(pushButton_reset_password);


        verticalLayout_password_settings->addLayout(horizontalLayout_password);

        label_password_hint = new QLabel(groupBox_password_settings);
        label_password_hint->setObjectName("label_password_hint");
        label_password_hint->setWordWrap(true);

        verticalLayout_password_settings->addWidget(label_password_hint);


        verticalLayout_settings_tab->addWidget(groupBox_password_settings);

        tabWidget->addTab(tab_system_settings, QString());

        verticalLayout_main->addWidget(tabWidget);

        MainWindow->setCentralWidget(centralwidget);
        menubar = new QMenuBar(MainWindow);
        menubar->setObjectName("menubar");
        menubar->setGeometry(QRect(0, 0, 1200, 22));
        menu_file = new QMenu(menubar);
        menu_file->setObjectName("menu_file");
        MainWindow->setMenuBar(menubar);
        statusbar = new QStatusBar(MainWindow);
        statusbar->setObjectName("statusbar");
        statusbar->setStyleSheet(QString::fromUtf8("QStatusBar { background-color: #f0f0f0; border-top: 1px solid #ccc; }"));
        MainWindow->setStatusBar(statusbar);

        menubar->addAction(menu_file->menuAction());
        menu_file->addAction(action_export);
        menu_file->addSeparator();
        menu_file->addAction(action_exit);

        retranslateUi(MainWindow);

        tabWidget->setCurrentIndex(0);


        QMetaObject::connectSlotsByName(MainWindow);
    } // setupUi

    void retranslateUi(QMainWindow *MainWindow)
    {
        MainWindow->setWindowTitle(QCoreApplication::translate("MainWindow", "\347\224\265\346\263\263\351\203\250\345\223\201\346\225\260\346\215\256\350\256\260\345\275\225\350\275\257\344\273\266", nullptr));
        action_export->setText(QCoreApplication::translate("MainWindow", "\345\257\274\345\207\272\346\225\260\346\215\256", nullptr));
        action_exit->setText(QCoreApplication::translate("MainWindow", "\351\200\200\345\207\272", nullptr));
        groupBox_agt_slot_list->setTitle(QCoreApplication::translate("MainWindow", "AGT\346\273\221\346\247\275\350\256\260\345\275\225\345\210\227\350\241\250", nullptr));
        groupBox_agt_slot_full_in->setTitle(QCoreApplication::translate("MainWindow", "\345\256\236\346\211\230\347\233\230\346\220\254\345\205\245", nullptr));
        QTableWidgetItem *___qtablewidgetitem = tableWidget_agt_slot_full_in->horizontalHeaderItem(0);
        ___qtablewidgetitem->setText(QCoreApplication::translate("MainWindow", "\346\273\221\346\247\275\345\217\267", nullptr));
        QTableWidgetItem *___qtablewidgetitem1 = tableWidget_agt_slot_full_in->horizontalHeaderItem(1);
        ___qtablewidgetitem1->setText(QCoreApplication::translate("MainWindow", "\350\275\246\345\236\213\344\273\243\347\240\201", nullptr));
        QTableWidgetItem *___qtablewidgetitem2 = tableWidget_agt_slot_full_in->horizontalHeaderItem(2);
        ___qtablewidgetitem2->setText(QCoreApplication::translate("MainWindow", "\350\275\246\345\236\213\345\220\215\347\247\260", nullptr));
        QTableWidgetItem *___qtablewidgetitem3 = tableWidget_agt_slot_full_in->horizontalHeaderItem(3);
        ___qtablewidgetitem3->setText(QCoreApplication::translate("MainWindow", "\346\227\245\346\234\237\346\227\266\351\227\264", nullptr));
        groupBox_agt_slot_full_out->setTitle(QCoreApplication::translate("MainWindow", "\345\256\236\346\211\230\347\233\230\346\220\254\345\207\272", nullptr));
        QTableWidgetItem *___qtablewidgetitem4 = tableWidget_agt_slot_full_out->horizontalHeaderItem(0);
        ___qtablewidgetitem4->setText(QCoreApplication::translate("MainWindow", "\346\273\221\346\247\275\345\217\267", nullptr));
        QTableWidgetItem *___qtablewidgetitem5 = tableWidget_agt_slot_full_out->horizontalHeaderItem(1);
        ___qtablewidgetitem5->setText(QCoreApplication::translate("MainWindow", "\350\275\246\345\236\213\344\273\243\347\240\201", nullptr));
        QTableWidgetItem *___qtablewidgetitem6 = tableWidget_agt_slot_full_out->horizontalHeaderItem(2);
        ___qtablewidgetitem6->setText(QCoreApplication::translate("MainWindow", "\350\275\246\345\236\213\345\220\215\347\247\260", nullptr));
        QTableWidgetItem *___qtablewidgetitem7 = tableWidget_agt_slot_full_out->horizontalHeaderItem(3);
        ___qtablewidgetitem7->setText(QCoreApplication::translate("MainWindow", "\346\227\245\346\234\237\346\227\266\351\227\264", nullptr));
        groupBox_agt_slot_empty_in->setTitle(QCoreApplication::translate("MainWindow", "\347\251\272\346\211\230\347\233\230\346\220\254\345\205\245", nullptr));
        QTableWidgetItem *___qtablewidgetitem8 = tableWidget_agt_slot_empty_in->horizontalHeaderItem(0);
        ___qtablewidgetitem8->setText(QCoreApplication::translate("MainWindow", "\346\273\221\346\247\275\345\217\267", nullptr));
        QTableWidgetItem *___qtablewidgetitem9 = tableWidget_agt_slot_empty_in->horizontalHeaderItem(1);
        ___qtablewidgetitem9->setText(QCoreApplication::translate("MainWindow", "\350\275\246\345\236\213\344\273\243\347\240\201", nullptr));
        QTableWidgetItem *___qtablewidgetitem10 = tableWidget_agt_slot_empty_in->horizontalHeaderItem(2);
        ___qtablewidgetitem10->setText(QCoreApplication::translate("MainWindow", "\350\275\246\345\236\213\345\220\215\347\247\260", nullptr));
        QTableWidgetItem *___qtablewidgetitem11 = tableWidget_agt_slot_empty_in->horizontalHeaderItem(3);
        ___qtablewidgetitem11->setText(QCoreApplication::translate("MainWindow", "\346\227\245\346\234\237\346\227\266\351\227\264", nullptr));
        groupBox_agt_slot_empty_out->setTitle(QCoreApplication::translate("MainWindow", "\347\251\272\346\211\230\347\233\230\346\220\254\345\207\272", nullptr));
        QTableWidgetItem *___qtablewidgetitem12 = tableWidget_agt_slot_empty_out->horizontalHeaderItem(0);
        ___qtablewidgetitem12->setText(QCoreApplication::translate("MainWindow", "\346\273\221\346\247\275\345\217\267", nullptr));
        QTableWidgetItem *___qtablewidgetitem13 = tableWidget_agt_slot_empty_out->horizontalHeaderItem(1);
        ___qtablewidgetitem13->setText(QCoreApplication::translate("MainWindow", "\350\275\246\345\236\213\344\273\243\347\240\201", nullptr));
        QTableWidgetItem *___qtablewidgetitem14 = tableWidget_agt_slot_empty_out->horizontalHeaderItem(2);
        ___qtablewidgetitem14->setText(QCoreApplication::translate("MainWindow", "\350\275\246\345\236\213\345\220\215\347\247\260", nullptr));
        QTableWidgetItem *___qtablewidgetitem15 = tableWidget_agt_slot_empty_out->horizontalHeaderItem(3);
        ___qtablewidgetitem15->setText(QCoreApplication::translate("MainWindow", "\346\227\245\346\234\237\346\227\266\351\227\264", nullptr));
        tabWidget->setTabText(tabWidget->indexOf(tab_agt_slot_records), QCoreApplication::translate("MainWindow", "AGT\346\273\221\346\247\275\350\256\260\345\275\225", nullptr));
        groupBox_ed2_visual->setTitle(QCoreApplication::translate("MainWindow", "ED2\344\272\247\347\272\277\345\217\257\350\247\206\345\214\226", nullptr));
        groupBox_data_table->setTitle(QCoreApplication::translate("MainWindow", "ED2\346\225\260\346\215\256\350\256\260\345\275\225", nullptr));
        QTableWidgetItem *___qtablewidgetitem16 = tableWidget_data->horizontalHeaderItem(0);
        ___qtablewidgetitem16->setText(QCoreApplication::translate("MainWindow", "\350\256\260\345\275\225\346\227\266\351\227\264", nullptr));
        QTableWidgetItem *___qtablewidgetitem17 = tableWidget_data->horizontalHeaderItem(1);
        ___qtablewidgetitem17->setText(QCoreApplication::translate("MainWindow", "\350\275\246\345\236\213\344\273\243\347\240\201", nullptr));
        QTableWidgetItem *___qtablewidgetitem18 = tableWidget_data->horizontalHeaderItem(2);
        ___qtablewidgetitem18->setText(QCoreApplication::translate("MainWindow", "\350\275\246\345\236\213\345\220\215\347\247\260", nullptr));
        QTableWidgetItem *___qtablewidgetitem19 = tableWidget_data->horizontalHeaderItem(3);
        ___qtablewidgetitem19->setText(QCoreApplication::translate("MainWindow", "\346\225\260\351\207\217", nullptr));
        QTableWidgetItem *___qtablewidgetitem20 = tableWidget_data->horizontalHeaderItem(4);
        ___qtablewidgetitem20->setText(QCoreApplication::translate("MainWindow", "\347\212\266\346\200\201", nullptr));
        QTableWidgetItem *___qtablewidgetitem21 = tableWidget->horizontalHeaderItem(0);
        ___qtablewidgetitem21->setText(QCoreApplication::translate("MainWindow", "\350\275\246\345\236\213\345\220\215\347\247\260", nullptr));
        QTableWidgetItem *___qtablewidgetitem22 = tableWidget->horizontalHeaderItem(1);
        ___qtablewidgetitem22->setText(QCoreApplication::translate("MainWindow", "\346\211\230\346\225\260", nullptr));
        QTableWidgetItem *___qtablewidgetitem23 = tableWidget->horizontalHeaderItem(2);
        ___qtablewidgetitem23->setText(QCoreApplication::translate("MainWindow", "\350\275\246\345\236\213\345\220\215\347\247\260", nullptr));
        QTableWidgetItem *___qtablewidgetitem24 = tableWidget->horizontalHeaderItem(3);
        ___qtablewidgetitem24->setText(QCoreApplication::translate("MainWindow", "\346\211\230\346\225\260", nullptr));
        groupBox_ed3_visual->setTitle(QCoreApplication::translate("MainWindow", "ED3\344\272\247\347\272\277\345\217\257\350\247\206\345\214\226", nullptr));
        groupBox_ed3_data_table->setTitle(QCoreApplication::translate("MainWindow", "ED3\346\225\260\346\215\256\350\256\260\345\275\225", nullptr));
        QTableWidgetItem *___qtablewidgetitem25 = tableWidget_ed3_data->horizontalHeaderItem(0);
        ___qtablewidgetitem25->setText(QCoreApplication::translate("MainWindow", "\350\256\260\345\275\225\346\227\266\351\227\264", nullptr));
        QTableWidgetItem *___qtablewidgetitem26 = tableWidget_ed3_data->horizontalHeaderItem(1);
        ___qtablewidgetitem26->setText(QCoreApplication::translate("MainWindow", "\350\275\246\345\236\213\344\273\243\347\240\201", nullptr));
        QTableWidgetItem *___qtablewidgetitem27 = tableWidget_ed3_data->horizontalHeaderItem(2);
        ___qtablewidgetitem27->setText(QCoreApplication::translate("MainWindow", "\350\275\246\345\236\213\345\220\215\347\247\260", nullptr));
        QTableWidgetItem *___qtablewidgetitem28 = tableWidget_ed3_data->horizontalHeaderItem(3);
        ___qtablewidgetitem28->setText(QCoreApplication::translate("MainWindow", "\346\225\260\351\207\217", nullptr));
        QTableWidgetItem *___qtablewidgetitem29 = tableWidget_ed3_data->horizontalHeaderItem(4);
        ___qtablewidgetitem29->setText(QCoreApplication::translate("MainWindow", "\347\212\266\346\200\201", nullptr));
        QTableWidgetItem *___qtablewidgetitem30 = tableWidget_2->horizontalHeaderItem(0);
        ___qtablewidgetitem30->setText(QCoreApplication::translate("MainWindow", "\350\275\246\345\236\213\345\220\215\347\247\260", nullptr));
        QTableWidgetItem *___qtablewidgetitem31 = tableWidget_2->horizontalHeaderItem(1);
        ___qtablewidgetitem31->setText(QCoreApplication::translate("MainWindow", "\346\211\230\346\225\260", nullptr));
        QTableWidgetItem *___qtablewidgetitem32 = tableWidget_2->horizontalHeaderItem(2);
        ___qtablewidgetitem32->setText(QCoreApplication::translate("MainWindow", "\350\275\246\345\236\213\345\220\215\347\247\260", nullptr));
        QTableWidgetItem *___qtablewidgetitem33 = tableWidget_2->horizontalHeaderItem(3);
        ___qtablewidgetitem33->setText(QCoreApplication::translate("MainWindow", "\346\211\230\346\225\260", nullptr));
        tabWidget->setTabText(tabWidget->indexOf(tab_data_record), QCoreApplication::translate("MainWindow", "\347\224\265\346\263\263\346\225\260\346\215\256\350\256\260\345\275\225", nullptr));
        groupBox_warehouse_list->setTitle(QCoreApplication::translate("MainWindow", "\345\272\223\345\255\230\345\214\272\345\210\227\350\241\250", nullptr));
        QTableWidgetItem *___qtablewidgetitem34 = tableWidget_warehouse->horizontalHeaderItem(0);
        ___qtablewidgetitem34->setText(QCoreApplication::translate("MainWindow", "\350\275\246\345\236\213\344\273\243\347\240\201", nullptr));
        QTableWidgetItem *___qtablewidgetitem35 = tableWidget_warehouse->horizontalHeaderItem(1);
        ___qtablewidgetitem35->setText(QCoreApplication::translate("MainWindow", "\350\275\246\345\236\213\345\220\215\347\247\260", nullptr));
        QTableWidgetItem *___qtablewidgetitem36 = tableWidget_warehouse->horizontalHeaderItem(2);
        ___qtablewidgetitem36->setText(QCoreApplication::translate("MainWindow", "\346\234\200\345\244\247\345\234\250\345\272\223/\345\217\260\357\274\2104H\357\274\211", nullptr));
        QTableWidgetItem *___qtablewidgetitem37 = tableWidget_warehouse->horizontalHeaderItem(3);
        ___qtablewidgetitem37->setText(QCoreApplication::translate("MainWindow", "\346\240\207\345\207\206\345\234\250\345\272\223/\345\217\260\357\274\2103.5H\357\274\211", nullptr));
        QTableWidgetItem *___qtablewidgetitem38 = tableWidget_warehouse->horizontalHeaderItem(4);
        ___qtablewidgetitem38->setText(QCoreApplication::translate("MainWindow", "\346\234\200\345\260\217\345\234\250\345\272\223/\345\217\260\357\274\2102.5H\357\274\211", nullptr));
        QTableWidgetItem *___qtablewidgetitem39 = tableWidget_warehouse->horizontalHeaderItem(5);
        ___qtablewidgetitem39->setText(QCoreApplication::translate("MainWindow", "\350\255\246\346\210\222\345\234\250\345\272\223/\345\217\260\357\274\2100.5H\357\274\211", nullptr));
        QTableWidgetItem *___qtablewidgetitem40 = tableWidget_warehouse->horizontalHeaderItem(6);
        ___qtablewidgetitem40->setText(QCoreApplication::translate("MainWindow", "\346\225\260\351\207\217", nullptr));
        QTableWidgetItem *___qtablewidgetitem41 = tableWidget_warehouse->horizontalHeaderItem(7);
        ___qtablewidgetitem41->setText(QCoreApplication::translate("MainWindow", "\345\256\236\346\211\230\347\233\230\357\274\210\344\270\252\357\274\211", nullptr));
        QTableWidgetItem *___qtablewidgetitem42 = tableWidget_warehouse->horizontalHeaderItem(8);
        ___qtablewidgetitem42->setText(QCoreApplication::translate("MainWindow", "\347\251\272\346\211\230\347\233\230\357\274\210\344\270\252\357\274\211", nullptr));
        QTableWidgetItem *___qtablewidgetitem43 = tableWidget_warehouse->horizontalHeaderItem(9);
        ___qtablewidgetitem43->setText(QCoreApplication::translate("MainWindow", "\345\244\207\347\224\250\345\234\250\345\272\223/\345\217\260", nullptr));
        label_warehouse_legend->setText(QCoreApplication::translate("MainWindow", "\345\233\276\344\276\213\357\274\232\347\272\242\350\211\262 \344\273\243\350\241\250\350\266\205\350\277\207\346\234\200\345\244\247\345\234\250\345\272\223\357\274\214\351\273\204\350\211\262 \344\273\243\350\241\250\345\260\221\344\272\216\346\234\200\345\260\217\345\234\250\345\272\223", nullptr));
        pushButton_edit_warehouse->setText(QCoreApplication::translate("MainWindow", "\344\277\256\346\224\271\346\225\260\351\207\217", nullptr));
        tabWidget->setTabText(tabWidget->indexOf(tab_warehouse_area), QCoreApplication::translate("MainWindow", "\345\272\223\345\214\272\347\256\241\347\220\206", nullptr));
        groupBox_assembly_summary->setTitle(QCoreApplication::translate("MainWindow", "\346\261\207\346\200\273\347\273\237\350\256\241", nullptr));
        label_summary_filter_start_time->setText(QCoreApplication::translate("MainWindow", "\345\274\200\345\247\213\346\227\266\351\227\264:", nullptr));
        dateTimeEdit_summary_start->setDisplayFormat(QCoreApplication::translate("MainWindow", "yyyy-MM-dd HH:mm", nullptr));
        label_summary_filter_end_time->setText(QCoreApplication::translate("MainWindow", "\347\273\223\346\235\237\346\227\266\351\227\264:", nullptr));
        dateTimeEdit_summary_end->setDisplayFormat(QCoreApplication::translate("MainWindow", "yyyy-MM-dd HH:mm", nullptr));
        label_summary_filter_model->setText(QCoreApplication::translate("MainWindow", "\350\275\246\345\236\213:", nullptr));
        pushButton_summary_search->setText(QCoreApplication::translate("MainWindow", "\346\220\234\347\264\242", nullptr));
        pushButton_summary_filter_clear->setText(QCoreApplication::translate("MainWindow", "\346\270\205\351\231\244", nullptr));
        checkBox_assembly_backup->setText(QCoreApplication::translate("MainWindow", "BACKUP", nullptr));
        label_assembly_model->setText(QCoreApplication::translate("MainWindow", "\350\275\246\345\236\213:", nullptr));
        label_summary_result->setStyleSheet(QCoreApplication::translate("MainWindow", "QLabel { font-size: 14px; font-weight: bold; }", nullptr));
        label_summary_result->setText(QCoreApplication::translate("MainWindow", "\346\220\234\347\264\242\347\273\223\346\236\234: 0", nullptr));
        groupBox_assembly_list->setTitle(QCoreApplication::translate("MainWindow", "\346\200\273\350\243\205\350\256\260\345\275\225\345\210\227\350\241\250", nullptr));
        QTableWidgetItem *___qtablewidgetitem44 = tableWidget_assembly->horizontalHeaderItem(0);
        ___qtablewidgetitem44->setText(QCoreApplication::translate("MainWindow", "\350\275\246\345\236\213\344\273\243\347\240\201", nullptr));
        QTableWidgetItem *___qtablewidgetitem45 = tableWidget_assembly->horizontalHeaderItem(1);
        ___qtablewidgetitem45->setText(QCoreApplication::translate("MainWindow", "\350\275\246\345\236\213\345\220\215\347\247\260", nullptr));
        QTableWidgetItem *___qtablewidgetitem46 = tableWidget_assembly->horizontalHeaderItem(2);
        ___qtablewidgetitem46->setText(QCoreApplication::translate("MainWindow", "\346\227\245\346\234\237", nullptr));
        groupBox_assembly_pickup->setTitle(QCoreApplication::translate("MainWindow", "\346\200\273\350\243\205\345\274\225\345\217\226\345\214\272\345\237\237", nullptr));
        pushButton_pickup_shift_toggle->setText(QCoreApplication::translate("MainWindow", "\347\231\275\347\217\255", nullptr));
        QTableWidgetItem *___qtablewidgetitem47 = tableWidget_assembly_pickup->horizontalHeaderItem(0);
        ___qtablewidgetitem47->setText(QCoreApplication::translate("MainWindow", "\350\275\246\345\236\213\345\220\215\347\247\260", nullptr));
        QTableWidgetItem *___qtablewidgetitem48 = tableWidget_assembly_pickup->horizontalHeaderItem(1);
        ___qtablewidgetitem48->setText(QCoreApplication::translate("MainWindow", "\345\274\225\345\217\226\346\225\260\351\207\217/\345\217\260", nullptr));
        QTableWidgetItem *___qtablewidgetitem49 = tableWidget_assembly_pickup->horizontalHeaderItem(2);
        ___qtablewidgetitem49->setText(QCoreApplication::translate("MainWindow", "\347\251\272\345\256\236\344\272\244\346\215\242\346\254\241\346\225\260", nullptr));
        tabWidget->setTabText(tabWidget->indexOf(tab_assembly_records), QCoreApplication::translate("MainWindow", "\346\200\273\350\243\205\350\256\260\345\275\225", nullptr));
        groupBox_add_model->setTitle(QCoreApplication::translate("MainWindow", "\346\267\273\345\212\240\350\275\246\345\236\213", nullptr));
        label_model_code->setText(QCoreApplication::translate("MainWindow", "\350\275\246\345\236\213\344\273\243\347\240\201:", nullptr));
        lineEdit_model_code->setPlaceholderText(QCoreApplication::translate("MainWindow", "\350\276\223\345\205\245\350\275\246\345\236\213\344\273\243\347\240\201", nullptr));
        label_model_name->setText(QCoreApplication::translate("MainWindow", "\350\275\246\345\236\213\345\220\215\347\247\260:", nullptr));
        lineEdit_model_name->setPlaceholderText(QCoreApplication::translate("MainWindow", "\350\276\223\345\205\245\350\275\246\345\236\213\345\220\215\347\247\260", nullptr));
        label_model_quantity->setText(QCoreApplication::translate("MainWindow", "\346\225\260\351\207\217:", nullptr));
        pushButton_add_model->setText(QCoreApplication::translate("MainWindow", "\346\267\273\345\212\240\350\275\246\345\236\213", nullptr));
        groupBox_model_list->setTitle(QCoreApplication::translate("MainWindow", "\350\275\246\345\236\213\345\210\227\350\241\250", nullptr));
        pushButton_clear_models->setText(QCoreApplication::translate("MainWindow", "\345\210\240\351\231\244\351\200\211\344\270\255\350\275\246\345\236\213", nullptr));
        pushButton_refresh->setText(QCoreApplication::translate("MainWindow", "\345\210\267\346\226\260", nullptr));
        pushButton_edit_models->setText(QCoreApplication::translate("MainWindow", "\344\277\256\346\224\271\350\275\246\345\236\213", nullptr));
        QTableWidgetItem *___qtablewidgetitem50 = tableWidget_models->horizontalHeaderItem(0);
        ___qtablewidgetitem50->setText(QCoreApplication::translate("MainWindow", "\350\243\205\351\205\215\347\274\226\345\217\267", nullptr));
        QTableWidgetItem *___qtablewidgetitem51 = tableWidget_models->horizontalHeaderItem(1);
        ___qtablewidgetitem51->setText(QCoreApplication::translate("MainWindow", "\350\275\246\345\236\213\344\273\243\347\240\201", nullptr));
        QTableWidgetItem *___qtablewidgetitem52 = tableWidget_models->horizontalHeaderItem(2);
        ___qtablewidgetitem52->setText(QCoreApplication::translate("MainWindow", "\350\275\246\345\236\213\345\220\215\347\247\260", nullptr));
        QTableWidgetItem *___qtablewidgetitem53 = tableWidget_models->horizontalHeaderItem(3);
        ___qtablewidgetitem53->setText(QCoreApplication::translate("MainWindow", "\346\225\260\351\207\217", nullptr));
        tabWidget->setTabText(tabWidget->indexOf(tab_model_management), QCoreApplication::translate("MainWindow", "\350\275\246\345\236\213\347\256\241\347\220\206", nullptr));
        groupBox_history_list->setTitle(QCoreApplication::translate("MainWindow", "\345\216\206\345\217\262\350\256\260\345\275\225\345\210\227\350\241\250", nullptr));
        radioButton_agt_slot_history->setText(QCoreApplication::translate("MainWindow", "AGT\346\273\221\346\247\275", nullptr));
        radioButton_ed_data_history->setText(QCoreApplication::translate("MainWindow", "\347\224\265\346\263\263\346\225\260\346\215\256", nullptr));
        radioButton_assembly_history->setText(QCoreApplication::translate("MainWindow", "\346\200\273\350\243\205\346\225\260\346\215\256", nullptr));
        label_history_start_time->setText(QCoreApplication::translate("MainWindow", "\345\274\200\345\247\213\346\227\266\351\227\264:", nullptr));
        dateTimeEdit_history_start->setDisplayFormat(QCoreApplication::translate("MainWindow", "yyyy-MM-dd HH:mm:ss", nullptr));
        label_history_end_time->setText(QCoreApplication::translate("MainWindow", "\347\273\223\346\235\237\346\227\266\351\227\264:", nullptr));
        dateTimeEdit_history_end->setDisplayFormat(QCoreApplication::translate("MainWindow", "yyyy-MM-dd HH:mm:ss", nullptr));
        pushButton_history_search->setText(QCoreApplication::translate("MainWindow", "\346\220\234\347\264\242", nullptr));
        groupBox_statistics->setTitle(QCoreApplication::translate("MainWindow", "\347\273\237\350\256\241\345\210\227\350\241\250", nullptr));
        QTableWidgetItem *___qtablewidgetitem54 = tableWidget_statistics->horizontalHeaderItem(0);
        ___qtablewidgetitem54->setText(QCoreApplication::translate("MainWindow", "\350\275\246\345\236\213\344\273\243\347\240\201", nullptr));
        QTableWidgetItem *___qtablewidgetitem55 = tableWidget_statistics->horizontalHeaderItem(1);
        ___qtablewidgetitem55->setText(QCoreApplication::translate("MainWindow", "\350\275\246\345\236\213\345\220\215\347\247\260", nullptr));
        QTableWidgetItem *___qtablewidgetitem56 = tableWidget_statistics->horizontalHeaderItem(2);
        ___qtablewidgetitem56->setText(QCoreApplication::translate("MainWindow", "\347\273\237\350\256\241\346\225\260\351\207\217", nullptr));
        tabWidget->setTabText(tabWidget->indexOf(tab_history_records), QCoreApplication::translate("MainWindow", "\345\216\206\345\217\262\350\256\260\345\275\225", nullptr));
        groupBox_tcp_settings->setTitle(QCoreApplication::translate("MainWindow", "PLC\351\200\232\350\256\257\350\256\276\347\275\256", nullptr));
        label_server_ip->setText(QCoreApplication::translate("MainWindow", "\346\234\215\345\212\241\345\231\250IP\345\234\260\345\235\200:", nullptr));
        lineEdit_server_ip->setText(QCoreApplication::translate("MainWindow", "127.0.0.1", nullptr));
        lineEdit_server_ip->setPlaceholderText(QCoreApplication::translate("MainWindow", "192.168.1.100", nullptr));
        label_server_port->setText(QCoreApplication::translate("MainWindow", "\347\253\257\345\217\243\345\217\267:", nullptr));
        pushButton_connect->setText(QCoreApplication::translate("MainWindow", "\350\277\236\346\216\245", nullptr));
        pushButton_disconnect->setText(QCoreApplication::translate("MainWindow", "\346\226\255\345\274\200", nullptr));
        label_connection_status->setText(QCoreApplication::translate("MainWindow", "\350\277\236\346\216\245\347\212\266\346\200\201: \346\234\252\350\277\236\346\216\245", nullptr));
        label_last_heartbeat->setText(QCoreApplication::translate("MainWindow", "\346\234\200\345\220\216\345\277\203\350\267\263: \346\227\240", nullptr));
        pushButton_save_tcp_config->setText(QCoreApplication::translate("MainWindow", "\344\277\235\345\255\230TCP\351\205\215\347\275\256", nullptr));
        groupBox_server_settings->setTitle(QCoreApplication::translate("MainWindow", "\346\234\215\345\212\241\347\253\257\351\200\232\350\256\257\350\256\276\347\275\256", nullptr));
        label_server_ip_address->setText(QCoreApplication::translate("MainWindow", "\346\234\215\345\212\241\345\231\250IP\345\234\260\345\235\200:", nullptr));
        lineEdit_server_ip_address->setText(QCoreApplication::translate("MainWindow", "127.0.0.1", nullptr));
        lineEdit_server_ip_address->setPlaceholderText(QCoreApplication::translate("MainWindow", "192.168.1.100", nullptr));
        label_server_port_number->setText(QCoreApplication::translate("MainWindow", "\347\253\257\345\217\243\345\217\267:", nullptr));
        pushButton_connect_server->setText(QCoreApplication::translate("MainWindow", "\350\277\236\346\216\245", nullptr));
        pushButton_disconnect_server->setText(QCoreApplication::translate("MainWindow", "\346\226\255\345\274\200", nullptr));
        label_server_connection_status->setText(QCoreApplication::translate("MainWindow", "\350\277\236\346\216\245\347\212\266\346\200\201: \346\234\252\350\277\236\346\216\245", nullptr));
        pushButton_save_server_config->setText(QCoreApplication::translate("MainWindow", "\344\277\235\345\255\230\346\234\215\345\212\241\347\253\257\351\205\215\347\275\256", nullptr));
        groupBox_database_settings->setTitle(QCoreApplication::translate("MainWindow", "\346\225\260\346\215\256\345\272\223\350\256\276\347\275\256", nullptr));
        label_db_host->setText(QCoreApplication::translate("MainWindow", "\344\270\273\346\234\272\345\234\260\345\235\200:", nullptr));
        lineEdit_db_host->setText(QCoreApplication::translate("MainWindow", "localhost", nullptr));
        lineEdit_db_host->setPlaceholderText(QCoreApplication::translate("MainWindow", "localhost \346\210\226 IP\345\234\260\345\235\200", nullptr));
        label_db_port->setText(QCoreApplication::translate("MainWindow", "\347\253\257\345\217\243:", nullptr));
        label_db_name->setText(QCoreApplication::translate("MainWindow", "\346\225\260\346\215\256\345\272\223\345\220\215:", nullptr));
        lineEdit_db_name->setText(QCoreApplication::translate("MainWindow", "edproject", nullptr));
        lineEdit_db_name->setPlaceholderText(QCoreApplication::translate("MainWindow", "\350\276\223\345\205\245\346\225\260\346\215\256\345\272\223\345\220\215\347\247\260", nullptr));
        label_db_user->setText(QCoreApplication::translate("MainWindow", "\347\224\250\346\210\267\345\220\215:", nullptr));
        lineEdit_db_user->setText(QCoreApplication::translate("MainWindow", "edproject_user1", nullptr));
        lineEdit_db_user->setPlaceholderText(QCoreApplication::translate("MainWindow", "\350\276\223\345\205\245\346\225\260\346\215\256\345\272\223\347\224\250\346\210\267\345\220\215", nullptr));
        label_db_password->setText(QCoreApplication::translate("MainWindow", "\345\257\206\347\240\201:", nullptr));
        lineEdit_db_password->setPlaceholderText(QCoreApplication::translate("MainWindow", "\350\276\223\345\205\245\346\225\260\346\215\256\345\272\223\345\257\206\347\240\201", nullptr));
        pushButton_save_database_config->setText(QCoreApplication::translate("MainWindow", "\344\277\235\345\255\230\346\225\260\346\215\256\345\272\223\351\205\215\347\275\256", nullptr));
        pushButton_test_database_connection->setText(QCoreApplication::translate("MainWindow", "\346\265\213\350\257\225\350\277\236\346\216\245", nullptr));
        label_database_hint->setStyleSheet(QCoreApplication::translate("MainWindow", "QLabel { color: #666; font-size: 10px; }", nullptr));
        label_database_hint->setText(QCoreApplication::translate("MainWindow", "\346\217\220\347\244\272: \351\205\215\347\275\256\345\260\206\344\277\235\345\255\230\345\210\260\347\250\213\345\272\217\347\233\256\345\275\225\344\270\213\347\232\204config.ini\346\226\207\344\273\266\344\270\255\357\274\214\344\277\256\346\224\271\351\205\215\347\275\256\345\220\216\351\234\200\350\246\201\351\207\215\345\220\257\347\250\213\345\272\217\346\211\215\350\203\275\347\224\237\346\225\210", nullptr));
        groupBox_delete_records->setTitle(QCoreApplication::translate("MainWindow", "\345\210\240\351\231\244\345\216\206\345\217\262\350\256\260\345\275\225", nullptr));
        label_delete_date->setText(QCoreApplication::translate("MainWindow", "\345\210\240\351\231\244\346\227\245\346\234\237\344\273\245\345\211\215\347\232\204\350\256\260\345\275\225:", nullptr));
        pushButton_delete_records->setText(QCoreApplication::translate("MainWindow", "\345\210\240\351\231\244\350\256\260\345\275\225", nullptr));
        label_delete_hint->setStyleSheet(QCoreApplication::translate("MainWindow", "QLabel { color: #666; font-size: 10px; }", nullptr));
        label_delete_hint->setText(QCoreApplication::translate("MainWindow", "\346\217\220\347\244\272: \345\260\206\345\210\240\351\231\244\351\200\211\344\270\255\346\227\245\346\234\237\344\271\213\345\211\215\347\232\204\346\211\200\346\234\211ED2\345\222\214ED3\350\256\260\345\275\225\357\274\210\344\270\215\345\214\205\346\213\254\351\200\211\344\270\255\346\227\245\346\234\237\345\275\223\345\244\251\347\232\204\350\256\260\345\275\225\357\274\211", nullptr));
        groupBox_shift_settings->setTitle(QCoreApplication::translate("MainWindow", "\347\217\255\346\254\241\346\227\266\351\227\264\350\256\276\347\275\256", nullptr));
        label_day_shift->setText(QCoreApplication::translate("MainWindow", "\346\227\251\347\217\255\346\227\266\351\227\264:", nullptr));
        timeEdit_day_shift_start->setDisplayFormat(QCoreApplication::translate("MainWindow", "HH:mm", nullptr));
        label_day_shift_to->setText(QCoreApplication::translate("MainWindow", "\350\207\263", nullptr));
        timeEdit_day_shift_end->setDisplayFormat(QCoreApplication::translate("MainWindow", "HH:mm", nullptr));
        label_night_shift->setText(QCoreApplication::translate("MainWindow", "\346\231\232\347\217\255\346\227\266\351\227\264:", nullptr));
        timeEdit_night_shift_start->setDisplayFormat(QCoreApplication::translate("MainWindow", "HH:mm", nullptr));
        label_night_shift_to->setText(QCoreApplication::translate("MainWindow", "\350\207\263", nullptr));
        timeEdit_night_shift_end->setDisplayFormat(QCoreApplication::translate("MainWindow", "HH:mm", nullptr));
        pushButton_save_shift_settings->setText(QCoreApplication::translate("MainWindow", "\344\277\235\345\255\230\350\256\276\347\275\256", nullptr));
        groupBox_password_settings->setTitle(QCoreApplication::translate("MainWindow", "\345\257\206\347\240\201\350\256\276\347\275\256", nullptr));
        label_old_password->setText(QCoreApplication::translate("MainWindow", "\345\275\223\345\211\215\345\257\206\347\240\201:", nullptr));
        label_new_password->setText(QCoreApplication::translate("MainWindow", "\346\226\260\345\257\206\347\240\201:", nullptr));
        label_confirm_password->setText(QCoreApplication::translate("MainWindow", "\347\241\256\350\256\244\345\257\206\347\240\201:", nullptr));
        pushButton_change_password->setText(QCoreApplication::translate("MainWindow", "\344\277\256\346\224\271\345\257\206\347\240\201", nullptr));
        pushButton_reset_password->setText(QCoreApplication::translate("MainWindow", "\351\207\215\347\275\256\345\257\206\347\240\201", nullptr));
        label_password_hint->setStyleSheet(QCoreApplication::translate("MainWindow", "QLabel { color: #666; font-size: 10px; }", nullptr));
        label_password_hint->setText(QCoreApplication::translate("MainWindow", "\346\217\220\347\244\272: \351\273\230\350\256\244\345\257\206\347\240\201\344\270\272666888\357\274\214\344\277\256\346\224\271\345\220\216\350\257\267\345\246\245\345\226\204\344\277\235\347\256\241\346\226\260\345\257\206\347\240\201\343\200\202\345\246\202\346\236\234\345\277\230\350\256\260\345\257\206\347\240\201\357\274\214\345\217\257\344\273\245\344\275\277\347\224\250\351\273\230\350\256\244\345\257\206\347\240\201666888\351\207\215\347\275\256\345\257\206\347\240\201", nullptr));
        tabWidget->setTabText(tabWidget->indexOf(tab_system_settings), QCoreApplication::translate("MainWindow", "\347\263\273\347\273\237\350\256\276\347\275\256", nullptr));
        menu_file->setTitle(QCoreApplication::translate("MainWindow", "\346\226\207\344\273\266", nullptr));
    } // retranslateUi

};

namespace Ui {
    class MainWindow: public Ui_MainWindow {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_MAINWINDOW_H
