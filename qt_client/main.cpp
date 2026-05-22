#include "mainwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    // 禁用Qt可访问性功能，避免Debug模式下的断言错误
    qputenv("QT_ACCESSIBILITY", "0");
    
    QApplication a(argc, argv);
    MainWindow w;
    w.show();
    return a.exec();
}
