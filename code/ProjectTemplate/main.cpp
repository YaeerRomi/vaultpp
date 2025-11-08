// main.cpp
#include <QApplication>
#include <QFile>
#include <iostream>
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
    //QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication app(argc, argv);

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
        std::cout << "CRITICAL: Failed to initialize libsodium. Exiting." << std::endl;
        return 1;
    }

    ApplicationContext ctx;
    DatabaseManager db;
    auto &enc = EncryptionManager::getInstance();
    AuthenticationManager auth(&db, &enc);
    UserManager uMgr(ctx, &db, &enc);
    VaultController controller(&ctx, &db, &enc, &auth, &uMgr);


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


    /*
    //Create Managers
    std::cout << "--- Initializing Managers ---" << std::endl;

    //Create Managers

    std::cout << "Managers created." << std::endl;

    std::cout << "\n--- Testing Database ---" << std::endl;
    if (!db.init()) {
        std::cout << "[FAIL] Failed to initialize the database. Exiting." << std::endl;
        return 1; // Exit if DB fails
    }
    std::cout << "[SUCCESS] Database initialized." << std::endl;

    // --- 2. Test User Creation ---
    std::string testUser = "console_user";
    std::string testPass = "S3cureP@ssword!";

    std::cout << "\n--- Testing User Manager ---" << std::endl;
    std::cout << "Attempting to create user: " << testUser << std::endl;

    // We're simulating a call that would come from the signup dialog
    bool userCreated = uMgr.CreateUser(testUser, testPass);

    if (userCreated) {
        std::cout << "[SUCCESS] User '" << testUser << "' created." << std::endl;
    } else {
        std::cout << "[INFO] User '" << testUser << "' may already exist. Test will proceed." << std::endl;
    }

    // --- 3. Test Authentication (Successful) ---
    std::cout << "\n--- Testing Authentication (Correct Password) ---" << std::endl;
    std::cout << "Attempting login for: " << testUser << std::endl;

    auto userOpt = ctx.getCurrentUser();
    //std::cout <<  userOpt.value().getMasterHash() << std::endl;
    // We're simulating a call that would come from the login dialog
    bool loginSuccess = auth.isValidLogin(userOpt.value().getUsername(), testPass);
    // std::cout << loginSuccess << std::endl;


    if (loginSuccess) {
        std::cout << "[SUCCESS] Login successful." << std::endl;

        // Check if ApplicationContext was updated //
        if (userOpt.has_value()) {
            std::cout << "[SUCCESS] ApplicationContext updated. Current user: " << userOpt.value().getUsername() << std::endl;
        } else {
            std::cout << "[FAIL] Login succeeded but ApplicationContext was not updated." << std::endl;
        }

    } else {
        std::cout << "[FAIL] Login failed for user '" << testUser << "'." << std::endl;
    }

    // --- 4. Test Authentication (Failed) ---
    std::cout << "\n--- Testing Authentication (Incorrect Password) ---" << std::endl;
    std::cout << "Attempting login for: " << testUser << " with wrong password." << std::endl;

    bool loginFail = auth.isValidLogin(testUser, "wrongpass");

    if (!loginFail) {
        std::cout << "[SUCCESS] Login correctly failed as expected." << std::endl;
    } else {
        std::cout << "[FAIL] Login succeeded with an incorrect password." << std::endl;
    }

    std::cout << "\n--- Test Complete ---" << std::endl;

    // We don't need app.exec() unless we have an event loop.
    // We return 0 to indicate the console app ran successfully.
    return 0;
*/
}
