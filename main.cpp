#include <QApplication>
#include "mainwindow.h"
#include "logger.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    
    // 设置应用程序信息
    app.setApplicationName("电泳部品数据记录软件");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("TOYOTA");
    
    // 初始化日志系统
    Logger* logger = Logger::instance();
    logger->initialize();
    logger->info("Main", "应用程序启动");
    
    // 创建主窗口
    MainWindow window;
    window.show();
    
    logger->info("Main", "主窗口已显示");
    
    int result = app.exec();
    
    logger->info("Main", "应用程序退出");
    return result;
}
