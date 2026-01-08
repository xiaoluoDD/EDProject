#include <QApplication>
#include "mainwindow.h"
#include "logger.h"
#include <QSharedMemory>
#include <QMessageBox>
#include <QSystemSemaphore>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    
    // 设置应用程序信息
    app.setApplicationName("电泳部品数据记录软件");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("TOYOTA");
    
    // 防止多实例运行
    QSharedMemory sharedMemory("EDProject_SingleInstance");
    if (!sharedMemory.create(1)) {
        // 如果共享内存已存在，说明已有实例在运行
        QMessageBox::warning(nullptr, "警告", "程序已在运行中，无法启动多个实例！");
        return 1;
    }
    
    // 初始化日志系统
    Logger* logger = Logger::instance();
    logger->initialize();
    logger->info("Main", "应用程序启动");
    
    // 创建主窗口
    MainWindow window;
    window.show();
    
    logger->info("Main", "主窗口已显示");
    
    int result = app.exec();
    
    // 释放共享内存
    sharedMemory.detach();
    
    logger->info("Main", "应用程序退出");
    return result;
}
