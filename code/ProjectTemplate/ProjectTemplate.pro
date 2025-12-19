QT       += core gui widgets sql

CONFIG += c++17

TARGET = ProjectTemplate
TEMPLATE = app

## For Windows Users
win32 {
    # Replace these paths with where you actually installed libsodium on your PC
    INCLUDEPATH += C:/libsodium/include
    LIBS += -LC:/libsodium/lib -lsodium
}

## For MacOS Users
macx {
    # Replace these paths with where you actually installed libsodium on you mac
    INCLUDEPATH += /usr/local/include
    INCLUDEPATH += /opt/homebrew/include

    LIBS += -L/usr/local/lib -L/opt/homebrew/lib -lsodium -L/opt/homebrew/opt/libsodium/lib -lsodium
    QMAKE_RPATHDIR += /usr/local/lib
    QMAKE_RPATHDIR += /opt/homebrew/lib

    ICON = $$PWD/resources/icons/app.icns
}

RC_ICONS = resources/icons/app.ico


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
        userfactory.cpp \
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
    userfactory.h \
    usermanager.h \
    vaultcontroller.h

FORMS += \
    logindialog.ui \
    mainwindow.ui

DISTFILES += \
    resources/icons/app.png

RESOURCES += \
    resources.qrc

SUBDIRS += \
    ../tests/tests.pro
