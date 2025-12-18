/**
 * databasemanager.cpp
 * * Implementation of the SQLite database layer.
 * Uses QSqlDatabase to manage the connection file "vault.db".
 * Handles strict type binding to prevent SQL injection.
 */

#include "databasemanager.h"
#include <QDir>


DatabaseManager::DatabaseManager() : db_(QSqlDatabase::addDatabase("QSQLITE"))
{
    QString path = QDir::currentPath();

    // Ensure the directory exists
    QDir db_dir(path);
    if (!db_dir.exists("database")) {
        qWarning() << "Database directory doesn't exist, creating it";
        db_dir.mkdir("database");
    }

    db_.setDatabaseName(path + "/database/vault.db");
    qWarning() << "Database path set to:" << db_.databaseName();

    init();
}

DatabaseManager::~DatabaseManager() {
    close();
}

bool DatabaseManager::open() {
    if (db_.open()) return true;
    qWarning() << "DatabaseManager::open failed:" << db_.lastError().text();
    return false;
}

void DatabaseManager::close() {
    db_.close();
}

bool DatabaseManager::init() {
    if (!open()) return false;
    bool ok = createTables();
    close();
    return ok;
}

bool DatabaseManager::createTables() {
    QSqlQuery query;
    // 1. Users Table: Stores authentication info and lockout policies
    bool ok = query.exec("CREATE TABLE IF NOT EXISTS users "
                         "(id INTEGER PRIMARY KEY AUTOINCREMENT, "
                         "username TEXT NOT NULL UNIQUE, "
                         "hashed_password TEXT NOT NULL, "
                         "kdf_salt TEXT NOT NULL,"
                         "failed_login_attempts INTEGER DEFAULT 0,"
                         "lockout_until TEXT,"
                         "max_lockout_duration_secs INTEGER NOT NULL DEFAULT 60)");

    if(!ok) qWarning() << "Failed to create users table:" << query.lastError().text();

    // 2. Items Table: Stores the actual encrypted vault data
    // Foreign Key links item to a specific user.
    ok = query.exec("CREATE TABLE IF NOT EXISTS items "
                    "(id INTEGER PRIMARY KEY AUTOINCREMENT, "
                    "user_id INTEGER, title TEXT, "
                    "username TEXT, password TEXT, "
                    "url TEXT, note TEXT, "
                    "FOREIGN KEY(user_id) REFERENCES users(id));");
    if(!ok) qWarning() << "Failed to create items table:" << query.lastError().text();

    return ok;
}



bool DatabaseManager::insertUser(const User& user) {
    if (!open()) return false;

    QSqlQuery query(db_);
    query.prepare("INSERT INTO users (username, hashed_password, kdf_salt) "
                  "VALUES (:username, :hash, :salt)");

    query.bindValue(":username", QString::fromStdString(user.getUsername()));
    query.bindValue(":hash", QString::fromStdString(user.getMasterHash()));
    query.bindValue(":salt", QString::fromStdString(user.getKdfSalt()));

    if (!query.exec()) {
        qWarning() << "DatabaseManager::insertUser failed:" << query.lastError().text();
        close();
        return false;
    }
    close();
    return true;
}

std::optional<User> DatabaseManager::getUser(const std::string& username) {
    // Helper logic: Open connection if not already open
    bool opened_here = false;
    if (!db_.isOpen()) {
        if (!open()) return std::nullopt;
        opened_here = true;
    }

    QSqlQuery query(db_);
    query.prepare(
        "SELECT username, hashed_password, kdf_salt, max_lockout_duration_secs "
        "FROM users WHERE username = :username"
        );
    query.bindValue(":username", QString::fromStdString(username));


    if (!query.exec()) {
        qWarning() << "DatabaseManager::getUser query failed:" << query.lastError().text();
        if (opened_here) close();
        return std::nullopt;
    }

    if (query.next()) {
        User user;
        user.setUsername(query.value(0).toString().toStdString());
        user.setMasterHash(query.value(1).toString().toStdString());
        user.setKdfSalt(query.value(2).toString().toStdString());
        // Load the user-specific lockout setting
        user.setLockoutSeconds(query.value(3).toInt());

        if (opened_here) close();
        return user;
    }

    if (opened_here) close();
    return std::nullopt;
}

int DatabaseManager::getUserId(const std::string& username) {
    bool opened_here = false;
    if (!db_.isOpen()) {
        if (!open()) return 0;
        opened_here = true;
    }

    QSqlQuery query(db_);

    query.prepare("SELECT id FROM users WHERE username = :username");
    query.bindValue(":username", QString::fromStdString(username));

    if (!query.exec()) {
        qWarning() << "DatabaseManager::getUserId query failed:" << query.lastError().text();
        if (opened_here) close();
        return 0;
    }

    int id = query.next() ? query.value(0).toInt() : 0;
    if (opened_here) close();
    return id;
}
// bool deleteUser(const std::string& username);

bool DatabaseManager::updateUser(const User& user) {
    if (!open()) return false;

    QSqlQuery query(db_);
    query.prepare("UPDATE users "
                  "SET hashed_password = :hash, kdf_salt = :salt, max_lockout_duration_secs = :max_secs "
                  "WHERE username = :username");

    query.bindValue(":hash", QString::fromStdString(user.getMasterHash()));
    query.bindValue(":salt", QString::fromStdString(user.getKdfSalt()));
    query.bindValue(":max_secs", user.getLockoutSeconds());
    query.bindValue(":username", QString::fromStdString(user.getUsername()));

    if (!query.exec()) {
        qWarning() << "DatabaseManager::updateUser failed:" << query.lastError().text();
        close();
        return false;
    }

    close();
    return true;
}

int DatabaseManager::insertItem(const User& user, const Item& item) {
    bool opened_here = false;
    if (!db_.isOpen()) {
        if (!open()) return 0;
        opened_here = true;
    }

    QSqlQuery query(db_);

    // We need the user's ID for the Foreign Key
    int id = getUserId(user.getUsername());
    if (id == 0) {
        qWarning() << "DatabaseManager::insertItem failed: Could not find user_id for" << QString::fromStdString(user.getUsername());
        close();
        return false;
    }

    query.prepare("INSERT INTO items (user_id, title, username, password, url, note) "
                  "VALUES (:user_id, :title, :username, :password, :url, :note)");
    query.bindValue(":user_id", id);
    query.bindValue(":title", QString::fromStdString(item.getTitle()));
    query.bindValue(":username", QString::fromStdString(item.getUsername()));
    query.bindValue(":password", QString::fromStdString(item.getPassword()));
    query.bindValue(":url", QString::fromStdString(item.getURL()));
    query.bindValue(":note", QString::fromStdString(item.getNote()));

    if (!query.exec()) {
        qWarning() << "DatabaseManager::insertItem failed:" << query.lastError().text();
        if (opened_here) close();
        return 0;
    }

    // Retrieve the auto-incremented ID generated by SQLite
    QVariant last_id = query.lastInsertId();
    int new_id = (last_id.isValid() ? last_id.toInt() : 0);


    if (opened_here) close();
    return new_id;
}

bool DatabaseManager::updateItemById(int id, const Item &item) {
    if (!open()) return false;

    QSqlQuery q(db_);
    q.prepare("UPDATE items SET title = :title, username = :username, password = :password, "
              "url = :url, note = :note WHERE id = :id");
    q.bindValue(":title", QString::fromStdString(item.getTitle()));
    q.bindValue(":username", QString::fromStdString(item.getUsername()));
    q.bindValue(":password", QString::fromStdString(item.getPassword()));
    q.bindValue(":url", QString::fromStdString(item.getURL()));
    q.bindValue(":note", QString::fromStdString(item.getNote()));
    q.bindValue(":id", id);

    bool ok = q.exec();
    if (!ok) qWarning() << q.lastError().text();
    close();
    return ok;
}

bool DatabaseManager::deleteItemById(const User& user, int id, const Item& item) {
    bool opened_here = false;
    if (!db_.isOpen()) {
        if (!open()) return false;
        opened_here = true;
    }

    QSqlQuery query(db_);

    int user_id = getUserId(user.getUsername());

    // Security check: Ensure the item actually belongs to the user requesting delete
    query.prepare("DELETE FROM items WHERE id = :id AND user_id = :user_id");
    query.bindValue(":id", id);
    query.bindValue(":user_id", user_id);

    if (!query.exec()) {
        qWarning() << "DatabaseManager::deleteItemById failed:" << query.lastError().text();
        if (opened_here) close();
        return false;
    }

    if (opened_here) close();
    return true;
}

DatabaseManager::LockoutState DatabaseManager::getLockoutState(const std::string& username) {
    LockoutState state;
    bool opened_here = false;
    if (!db_.isOpen()) {
        if (!open()) return state;
        opened_here = true;
    }

    QSqlQuery query(db_);
    query.prepare("SELECT failed_login_attempts, lockout_until FROM users WHERE username = :username");
    query.bindValue(":username", QString::fromStdString(username));

    if (!query.exec()) {
        qWarning() << "DatabaseManager::getLockoutState failed:" << query.lastError().text();
        if (opened_here) close();
        return state;
    }

    if (query.next()) {
        state.failed_attempts = query.value(0).toInt();
        QString lockout_time_str = query.value(1).toString();
        state.lockout_until = QDateTime::fromString(lockout_time_str, Qt::ISODate);
    }

    if (opened_here) close();
    return state;
}
bool DatabaseManager::updateFailedLoginAttempts(const std::string& username, int new_attempts) {
    bool opened_here = false;
    if (!db_.isOpen()) {
        if (!open()) return false;
        opened_here = true;
    }

    QSqlQuery query(db_);
    query.prepare("UPDATE users SET failed_login_attempts = :attempts WHERE username = :username");
    query.bindValue(":attempts", new_attempts);
    query.bindValue(":username", QString::fromStdString(username));

    if (!query.exec()) {
        qWarning() << "DatabaseManager::updateFailedLoginAttempts failed:" << query.lastError().text();
        if (opened_here) close();
        return false;
    }

    if (opened_here) close();
    return true;
}

bool DatabaseManager::setLockoutTime(const std::string& username, const QDateTime& lockout_until) {
    bool opened_here = false;
    if (!db_.isOpen()) {
        if (!open()) return false;
        opened_here = true;
    }

    QSqlQuery query(db_);
    query.prepare("UPDATE users SET lockout_until = :lockout_until WHERE username = :username");
    query.bindValue(":lockout_until", lockout_until.toString(Qt::ISODate));
    query.bindValue(":username", QString::fromStdString(username));

    if (!query.exec()) {
        qWarning() << "DatabaseManager::setLockoutTime failed:" << query.lastError().text();
        if (opened_here) close();
        return false;
    }

    if (opened_here) close();
    return true;

}
bool DatabaseManager::resetLockoutState(const std::string& username) {
    bool opened_here = false;
    if (!db_.isOpen()) {
        if (!open()) return false;
        opened_here = true;
    }

    QSqlQuery query(db_);
    query.prepare("UPDATE users SET failed_login_attempts = 0, lockout_until = NULL WHERE username = :username");
    query.bindValue(":username", QString::fromStdString(username));

    if (!query.exec()) {
        qWarning() << "DatabaseManager::resetLockoutState failed:" << query.lastError().text();
        if (opened_here) close();
        return false;
    }

    if (opened_here) close();
    return true;

}

std::vector<Item> DatabaseManager::getItemsForUser(const User& user) {
    std::vector<Item> items;
    if (!open()) return items;

    QSqlQuery query(db_);

    int user_id = getUserId(user.getUsername());

    query.prepare("SELECT * FROM items WHERE user_id = :user_id");
    query.bindValue(":user_id", user_id);

    if (!query.exec()) {
        qWarning() << "DatabaseManager::getItemsForUser failed:" << query.lastError().text();
        close();
        return items;
    }

    while (query.next()) {
        // Indexes: 0=id, 1=user_id, 2=title, 3=username, 4=password, 5=url, 6=notes
        int id = query.value(0).toInt();
        std::string title = query.value(2).toString().toStdString();
        std::string item_username = query.value(3).toString().toStdString();
        std::string password = query.value(4).toString().toStdString();
        std::string url = query.value(5).toString().toStdString();
        std::string note = query.value(6).toString().toStdString();

        Item item(id, title, item_username, password, url, note);
        items.push_back(item);
    }

    close();
    return items;
}


// Future Implementation -- Unused
std::vector<std::string> getUsernames() {
    qWarning() << "DatabaseManager::getUsernames() is not implemented.";
    return {};
}

std::vector<std::string> getAllCredentials() {
    qWarning() << "DatabaseManager::getAllCredentials() is not implemented.";
    return {};
}

std::vector<Item> searchByTitle() {
    qWarning() << "DatabaseManager::searchByTitle() is not implemented.";
    return {};
}
