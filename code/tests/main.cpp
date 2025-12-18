// code/tests/main.cpp
#include <QCoreApplication>
#include <gtest/gtest.h>
#include <gmock/gmock.h>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    // Initialize Google Test and Google Mock as per the framework requirements
    ::testing::InitGoogleTest(&argc, argv);
    ::testing::InitGoogleMock(&argc, argv);

    return RUN_ALL_TESTS();
}
