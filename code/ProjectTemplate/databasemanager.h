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

/**
 * @brief The DatabaseManager class handles all direct interactions with the SQLite database.
 *
 * Responsibilities:
 * - initializing the database file and tables.
 * - executing SQL queries for User and Item management.
 * - Mapping between SQL results and C++ objects (User/Item).
 */
class DatabaseManager
{
public:
    explicit DatabaseManager();
    virtual ~DatabaseManager();

    /**
     * @brief Initializes the database connection and creates tables if they don't exist.
     * @return True if initialization was successful.
     */
    bool init();

    /**
     * @brief Structure to hold the current persistent lockout state for a user.
     */
    struct LockoutState {
        int failed_attempts = 0;
        QDateTime lockout_until;
        bool isLockedOut() const {
            return lockout_until.isValid() && QDateTime::currentDateTime() < lockout_until;
        }
    };

    // --- User CRUD Methods ---

    /**
     * @brief Inserts a new user record into the database.
     * @param user The user object containing username, hash, and salt.
     */
    virtual bool insertUser(const User& user);

    /**
     * @brief Retrieves a user record by username.
     * @return A User object if found, or std::nullopt if not.
     */
    virtual std::optional<User> getUser(const std::string& username);

    /**
     * @brief Helper to get the internal SQL ID for a username.
     */
    virtual int getUserId(const std::string& username);

    /**
     * @brief Updates user settings (e.g., new password hash or lockout settings).
     */
    virtual bool updateUser(const User& user);

    // --- Item CRUD Methods ---

    /**
     * @brief Saves a new vault item for a specific user.
     * @return The ID of the newly inserted item, or 0 on failure.
     */
    virtual int insertItem(const User& user, const Item& item);

    /**
     * @brief Updates an existing item's fields (title, username, enc_password, etc.).
     */
    virtual bool updateItemById(int id, const Item &item);

    /**
     * @brief Deletes a specific item belonging to a user.
     */
    virtual bool deleteItemById(const User& user, int id, const Item& item);

    /**
     * @brief Retrieves all items associated with a specific user.
     */
    virtual std::vector<Item> getItemsForUser(const User& user);

    // --- Lockout / Security Methods ---

    virtual LockoutState getLockoutState(const std::string& username);
    virtual bool updateFailedLoginAttempts(const std::string& username, int new_attempts);
    virtual bool setLockoutTime(const std::string& username, const QDateTime& lockout_until);
    virtual bool resetLockoutState(const std::string& username);


    // --- Debug / Future Implementation ---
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
