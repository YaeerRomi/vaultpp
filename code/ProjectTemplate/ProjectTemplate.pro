QT       += core gui widgets sql

CONFIG += c++17

TARGET = ProjectTemplate
TEMPLATE = app

macx {
    INCLUDEPATH += /usr/local/include
    INCLUDEPATH += /opt/homebrew/include

    LIBS += -L/usr/local/lib -L/opt/homebrew/lib -lsodium -L/opt/homebrew/opt/libsodium/lib -lsodium
    QMAKE_RPATHDIR += /usr/local/lib
    QMAKE_RPATHDIR += /opt/homebrew/lib
}

SOURCES += \
        applicationcontext.cpp \
        authenticationmanager.cpp \
        databasemanager.cpp \
        encryptionmanager.cpp \
        item.cpp \
        itemmanager.cpp \
        logindialog.cpp \
        main.cpp \
        mainwindow.cpp \
        passwordanalyzer.cpp \
        passwordgenerator.cpp \
        user.cpp \
        usermanager.cpp \
        vaultcontroller.cpp

HEADERS += \
    applicationcontext.h \
    authenticationmanager.h \
    databasemanager.h \
    encryptionmanager.h \
    item.h \
    itemmanager.h \
    logindialog.h \
    mainwindow.h \
    passwordanalyzer.h \
    passwordgenerator.h \
    user.h \
    usermanager.h \
    vaultcontroller.h

FORMS += \
    logindialog.ui \
    mainwindow.ui

DISTFILES +=
