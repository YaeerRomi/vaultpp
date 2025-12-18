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
    virtual ~DatabaseManager();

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
    virtual bool insertUser(const User& user);
    virtual std::optional<User> getUser(const std::string& username);
    virtual int getUserId(const std::string& username);
    // bool deleteUser(const std::strUing& username);
    virtual bool updateUser(const User& user);

    // Item CRUD Methods
    virtual int insertItem(const User& user, const Item& item);
    virtual bool updateItemById(int id, const Item &item);
    virtual bool deleteItemById(const User& user, int id, const Item& item);
    virtual std::vector<Item> getItemsForUser(const User& user);

    // Lockout Methods
    virtual LockoutState getLockoutState(const std::string& username);
    virtual bool updateFailedLoginAttempts(const std::string& username, int new_attempts);
    virtual bool setLockoutTime(const std::string& username, const QDateTime& lockout_until);
    virtual bool resetLockoutState(const std::string& username);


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
