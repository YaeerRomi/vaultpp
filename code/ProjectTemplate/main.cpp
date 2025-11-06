// main.cpp
#include <QApplication>
#include <QFile>
#include <iostream>

#include "mainwindow.h"
#include "logindialog.h"

//Managers
#include "databasemanager.h"
#include "encryptionmanager.h"
#include "applicationcontext.h"
#include "authenticationmanager.h"
#include "usermanager.h"

int main(int argc, char **argv) {
    QApplication app(argc, argv);

    //Create Managers
    DatabaseManager db;
    EncryptionManager enc;
    ApplicationContext ctx;
    AuthenticationManager auth(&db, &enc);
    UserManager uMgr(ctx, &db, &enc);

    MainWindow w;
    LoginDialog dlg;
    w.show();

    return app.exec();
}
