TEMPLATE = app
CONFIG += console c++17
CONFIG -= app_bundle

QT += core gui widgets sql

QT += sql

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
        main.cpp \
        passwordgenerator.cpp \
        passwordmanager.cpp \
        test_database.cpp \
        user.cpp \
        usermanager.cpp

HEADERS += \
    authenticationmanager.h \
    credential.h \
    databasemanager.h \
    encryptionmanager.h \
    passwordgenerator.h \
    passwordmanager.h \
    user.h \
    usermanager.h

