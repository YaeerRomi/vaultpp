#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H


#include <optional>
#include <vector>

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
        int failed_attempts = 0;
        QDateTime lockout_until;
        bool isLockedOut() const {
            return lockout_until.isValid() && QDateTime::currentDateTime() < lockout_until;
        }
    };

    // User methods
    bool insertUser(const User& user);
    std::optional<User> getUser(const std::string& username);
    int getUserId(const std::string& username);
    // bool deleteUser(const std::strUing& username);
    bool updateUser(const User& user);

    // Item CRUD Methods
    int insertItem(const User& user, const Item& item);
    bool updateItemById(int id, const Item &item);
    bool deleteItemById(const User& user, int id, const Item& item);
    std::vector<Item> getItemsForUser(const User& user);

    // Lockout Methods
    LockoutState getLockoutState(const std::string& username);
    bool updateFailedLoginAttempts(const std::string& username, int new_attempts);
    bool setLockoutTime(const std::string& username, const QDateTime& lockout_until);
    bool resetLockoutState(const std::string& username);


    // Getters
    std::vector<std::string> getUsernames();
    std::vector<std::string> getAllCredentials();
    std::vector<Item> searchByTitle();

private:
    bool open();
    void close();
    bool createTables();

    QSqlDatabase db_;
};

#endif // DATABASEMANAGER_H
