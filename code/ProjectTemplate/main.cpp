// main.cpp
#include <QApplication>
#include <QFile>
#include "mainwindow.h"
#include "logindialog.h"

int main(int argc, char **argv) {
    // enable high DPI scaling before creating QApplication (optional but useful)
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication app(argc, argv);

    MainWindow w;
    LoginDialog dlg;
    w.show();

    return app.exec();
}
