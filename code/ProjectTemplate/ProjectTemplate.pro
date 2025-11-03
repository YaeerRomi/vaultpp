TEMPLATE = app
CONFIG += console c++17
CONFIG -= app_bundle

QT += core gui widgets sql

QT += sql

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
