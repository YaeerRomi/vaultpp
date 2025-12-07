#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H


#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QStandardPaths>
#include <QDir>
#include <QString>
#include <QDateTime>

#include "user.h"
#include "item.h"

class DatabaseManager
{
public:
    explicit DatabaseManager();
    ~DatabaseManager();

    bool init();

    // Structure to hold the current presistent lockout state
    struct LockoutState {
        int failedAttempts = 0;
        QDateTime lockoutUntil;
        bool isLockedOut() const {
            return lockoutUntil.isValid() && QDateTime::currentDateTime() < lockoutUntil;
        }
    };

    // User methods
    bool insertUser(const User& user);
    std::optional<User> getUser(const std::string& login_id);
    int getUserId(const std::string& login_id);
    // bool deleteUser(const std::strUing& username);
    bool updateUser(const User& user);

    // Item CRUD Methods
    int insertItem(const User& user, const Item& item);
    bool updateItemById(int id, const Item &item);
    bool deleteItemById(const User& user, int id, const Item& item);
    std::vector<Item> getItemsForUser(const User& user);

    // Lockout Methods
    LockoutState getLockoutState(const std::string& login_id);
    bool updateFailedLoginAttempts(const std::string& login_id, int newAttempts);
    bool setLockoutTime(const std::string& login_id, const QDateTime& lockoutUntil);
    bool resetLockoutState(const std::string& login_id);


    // Getters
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
