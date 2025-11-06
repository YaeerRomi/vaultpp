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
    explicit DatabaseManager(const QString& path);
    ~DatabaseManager();

    bool init();

    // User methods
    bool insertUser(const User& user);
    std::optional<User> getUser(const std::string& login_id);
    int getUserId(const std::string& login_id);
    // bool deleteUser(const std::string& username);

    // Item Methods
    bool insertItem(const User& user, const Item& item);
    bool deleteItem(const User& user, const Item& item);
    std::vector<Item> getItemsForUser(const User& user);

    std::vector<std::string> getUsernames();

    std::vector<std::string> getAllCredentials();

    std::vector<Item> searchByTitle();

private:
    bool open();
    void close();
    bool createTables();

    QSqlDatabase m_db;
    std::string dbPath_;

};

#endif // DATABASEMANAGER_H
