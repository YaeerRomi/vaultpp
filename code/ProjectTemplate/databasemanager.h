#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H


#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QStandardPaths>
#include <QDir>
#include <QString>

#include "user.h"
#include "item.h"

class DatabaseManager
{
public:
    DatabaseManager();

    void createTables();

    bool insertUser(User user);

    //bool deleteUser(User user);

    std::optional<User> getUser(std::string userID);

    bool insertItem(Item item);

    bool deleteItem(Item item);

    Item getItem();

    std::vector<std::string> getUsernames();

    std::vector<std::string> getAllCredentials();

    std::vector<Item> searchByTitle();

private:
    QSqlDatabase db_;
    QString dbPath_;

};

#endif // DATABASEMANAGER_H
