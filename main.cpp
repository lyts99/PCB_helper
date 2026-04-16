#include <QApplication>
#include <QMessageBox>
#include <QDebug>
#include "src/gui/mainwindow.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    // 设置应用信息
    QApplication::setApplicationName("PCB-Assistant");
    QApplication::setApplicationVersion("1.0.0");
    QApplication::setOrganizationName("PCB-Assistant");
    QApplication::setOrganizationDomain("pcb-assistant.example.com");

    // 设置样式
    QApplication::setStyle("Fusion");

    // 初始化主窗口
    MainWindow window;
    window.show();

    return QApplication::exec();
}
