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
    explicit DatabaseManager();
    ~DatabaseManager();

    bool init();

    // User methods
    bool insertUser(const User& user);
    std::optional<User> getUser(const std::string& login_id);
    int getUserId(const std::string& login_id);
    // bool deleteUser(const std::strUing& username);

    // Item Methods
    int insertItem(const User& user, const Item& item);
    bool updateItemById(int id, const Item &item);
    bool deleteItemById(const User& user, int id, const Item& item);
    std::vector<Item> getItemsForUser(const User& user);

    std::vector<std::string> getUsernames();

    std::vector<std::string> getAllCredentials();

    std::vector<Item> searchByTitle();

private:
    bool open();
    void close();
    bool createTables();

    QSqlDatabase m_db;
};

#endif // DATABASEMANAGER_H
