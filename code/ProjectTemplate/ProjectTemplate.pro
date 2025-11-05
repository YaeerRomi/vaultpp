QT       += core gui widgets

CONFIG += c++17

TARGET = ProjectTemplate
TEMPLATE = app

macx {
    INCLUDEPATH += /usr/local/include
    INCLUDEPATH += /opt/homebrew/include

    LIBS += -L/usr/local/lib -L/opt/homebrew/lib -lsodium
    QMAKE_RPATHDIR += /usr/local/lib
    QMAKE_RPATHDIR += /opt/homebrew/lib
}

SOURCES += \
        authenticationmanager.cpp \
        credential.cpp \
        databasemanager.cpp \
        encryptionmanager.cpp \
        logindialog.cpp \
        main.cpp \
        mainwindow.cpp \
        passwordgenerator.cpp \
        passwordmanager.cpp \
        user.cpp \
        usermanager.cpp

HEADERS += \
    authenticationmanager.h \
    credential.h \
    databasemanager.h \
    encryptionmanager.h \
    logindialog.h \
    mainwindow.h \
    passwordgenerator.h \
    passwordmanager.h \
    user.h \
    usermanager.h

<<<<<<< HEAD
FORMS += \
    logindialog.ui \
    mainwindow.ui

DISTFILES +=
=======
>>>>>>> feature/encryption-manager
