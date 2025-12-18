// main.cpp
#include <QApplication>
#include <QFile>
#include <QMessageBox>
#include <QDebug>
#include <sodium.h>
#include <exception>
#include <cstdlib>

#include "mainwindow.h"
#include "logindialog.h"

//Managers
#include "databasemanager.h"
#include "encryptionmanager.h"
#include "applicationcontext.h"
#include "authenticationmanager.h"
#include "usermanager.h"
#include "vaultcontroller.h"

int main(int argc, char **argv) {
    QApplication app(argc, argv);

    app.setWindowIcon(QIcon(":/icons/app.png"));

    std::set_terminate([](){
        qCritical() << "std::terminate invoked";
        if (auto ex = std::current_exception()) {
            try {
                std::rethrow_exception(ex);
            } catch (const std::exception &e) {
                qCritical() << "Uncaught exception:" << e.what();
            } catch (...) {
                qCritical() << "Uncaught non-std exception";
            }
        } else {
            qCritical() << "No current exception";
        }
        std::abort();
    });

    if (sodium_init() < 0) {
        qCritical() << "Failed to initialize libsodium. Exiting.";
        return 1;
    }

    ApplicationContext ctx;
    DatabaseManager db;
    auto &enc = EncryptionManager::getInstance();
    AuthenticationManager auth(&db, &enc, &ctx);
    UserManager user_mgr(ctx, &db, &enc);
    VaultController controller(&ctx, &db, &enc, &auth, &user_mgr);


    LoginDialog login(nullptr, &ctx, &controller);

    if (login.exec() != QDialog::Accepted) {
        return 0;
    }

    if (!ctx.getCurrentUser().has_value()) {
        qCritical() << "Login dialog accepted but no current user in context.";
        return 1;
    }

    // Launch Main Window
    MainWindow w(nullptr, &ctx, &controller);
    w.show();

    return app.exec();
}
