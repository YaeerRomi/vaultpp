# code/tests/tests.pro

QT += core testlib sql
QT -= gui

CONFIG += c++17 console
CONFIG -= app_bundle

TARGET = run_tests

INCLUDEPATH += /opt/homebrew/include \
               /usr/local/include

LIBS += -L/opt/homebrew/lib \
        -L/usr/local/lib \
        -lgtest -lgtest_main -lgmock \
        -lsodium


INCLUDEPATH += ../ProjectTemplate

SOURCES += ../ProjectTemplate/usermanager.cpp \
           ../ProjectTemplate/passwordgenerator.cpp \
           ../ProjectTemplate/encryptionmanager.cpp \
           ../ProjectTemplate/databasemanager.cpp \
           ../ProjectTemplate/applicationcontext.cpp \
           ../ProjectTemplate/user.cpp \
           ../ProjectTemplate/item.cpp \
           ../ProjectTemplate/userfactory.cpp \
           main.cpp \
           tst_passwordgenerator.cpp \
           tst_usermanager.cpp

HEADERS += ../ProjectTemplate/usermanager.h \
           ../ProjectTemplate/passwordgenerator.h \
           ../ProjectTemplate/databasemanager.h \
           ../ProjectTemplate/userfactory.h
