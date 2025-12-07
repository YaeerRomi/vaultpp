#include "databasemanager.h"
#include <QDir>

#include <iostream>


DatabaseManager::DatabaseManager() : m_db(QSqlDatabase::addDatabase("QSQLITE"))
{
    QString path = QDir::currentPath();

    QDir dbDir(path);
    if (!dbDir.exists("database")) {
        qWarning() << "Database directory doesn't exist, creating it";
        dbDir.mkdir("database");
    }

    m_db.setDatabaseName(path + "/database/vault.db");
    qWarning() << "Database path set to:" << m_db.databaseName();

    init();
}

DatabaseManager::~DatabaseManager() {
    close();
}

bool DatabaseManager::open() {
    if (m_db.open()) return true;
    qWarning() << "DatabaseManager::open failed:" << m_db.lastError().text();
    return false;
}

void DatabaseManager::close() {
    m_db.close();
}

bool DatabaseManager::init() {
    if (!open()) return false;
    bool ok = createTables();
    close();
    return ok;
}

bool DatabaseManager::createTables() {
    QSqlQuery query;
    bool ok = query.exec("CREATE TABLE IF NOT EXISTS users "
                         "(id INTEGER PRIMARY KEY AUTOINCREMENT, "
                         "login_id TEXT NOT NULL UNIQUE, "
                         "hashed_password TEXT NOT NULL, "
                         "kdf_salt TEXT NOT NULL,"
                         "failed_login_attempts INTEGER DEFAULT 0,"
                         "lockout_until TEXT,"
                         "max_lockout_duration_secs INTEGER NOT NULL DEFAULT 60)");

    if(!ok) qWarning() << "Failed to create users table:" << query.lastError().text();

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

    QSqlQuery query;
    query.prepare("INSERT INTO users (login_id, hashed_password, kdf_salt) VALUES (?, ?, ?)");

    query.addBindValue(QString::fromStdString(user.getUsername()));
    query.addBindValue(QString::fromStdString(user.getMasterHash().c_str()));

    query.addBindValue(QString::fromStdString((user.getKdfSalt())));
    //query.addBindValue(user.getAttempts());

    if (!query.exec()) {
        qWarning() << "DatabaseManager::insertUser failed:" << query.lastError().text();
        close();
        return false;
    }
    close();
    return true;
}

// User methods
std::optional<User> DatabaseManager::getUser(const std::string& login_id) {
    bool openedHere = false;
    if (!m_db.isOpen()) {
        if (!open()) return std::nullopt;
        openedHere = true;
    }

    QSqlQuery query;
    query.prepare(
        "SELECT login_id, hashed_password, kdf_salt, max_lockout_duration_secs "
        "FROM users WHERE login_id = ?"
        );
    query.addBindValue(QString::fromStdString(login_id));

    std::cout << "Username: " << login_id << std::endl;

    if (!query.exec()) {
        qWarning() << "DatabaseManager::getUser query failed:" << query.lastError().text();
        if (openedHere) close();
        return std::nullopt;
    }

    if (query.next()) {
        User user;
        user.setUsername(query.value(0).toString().toStdString());
        user.setMasterHash(query.value(1).toString().toStdString());
        user.setKdfSalt(query.value(2).toString().toStdString());

        // 🔑 load lockout duration from DB
        user.setLockoutSeconds(query.value(3).toInt());

        if (openedHere) close();
        return user;
    }

    if (openedHere) close();
    return std::nullopt;
}

int DatabaseManager::getUserId(const std::string& login_id) {
    bool openedHere = false;
    if (!m_db.isOpen()) {
        if (!open()) return 0;
        openedHere = true;
    }

    QSqlQuery query;

    query.prepare("SELECT id FROM users WHERE login_id = ?");
    query.addBindValue(QString::fromStdString(login_id));

    if (!query.exec()) {
        qWarning() << "DatabaseManager::getUserId query failed:" << query.lastError().text();
        if (openedHere) close();
        return 0;
    }

    int id = query.next() ? query.value(0).toInt() : 0;
    if (openedHere) close();
    return id;
}
// bool deleteUser(const std::string& username);

bool DatabaseManager::updateUser(const User& user) {
    if (!open()) return false;

    QSqlQuery query;
    query.prepare("UPDATE users "
                  "SET hashed_password = ?, kdf_salt = ?, max_lockout_duration_secs = ? "
                  "WHERE login_id = ?");

    query.addBindValue(QString::fromStdString(user.getMasterHash()));
    query.addBindValue(QString::fromStdString(user.getKdfSalt()));
    query.addBindValue(user.getLockoutSeconds());
    query.addBindValue(QString::fromStdString(user.getUsername()));

    if (!query.exec()) {
        qWarning() << "DatabaseManager::updateUser failed:" << query.lastError().text();
        close();
        return false;
    }

    close();
    return true;
}

// Item Methods
int DatabaseManager::insertItem(const User& user, const Item& item) {
    bool openedHere = false;
    if (!m_db.isOpen()) {
        if (!open()) return 0;
        openedHere = true;
    }

    QSqlQuery query;

    int id = getUserId(user.getUsername());
    if (id == 0) {
        qWarning() << "DatabaseManager::insertItem failed: Could not find user_id for" << QString::fromStdString(user.getUsername());
        close();
        return false;
    }

    query.prepare("INSERT INTO items (user_id, title, username, password, url, note) "
                  "VALUES (?, ?, ?, ?, ?, ?)");
    query.addBindValue(id);
    query.addBindValue(QString::fromStdString(item.getTitle()));
    query.addBindValue(QString::fromStdString(item.getUsername()));
    query.addBindValue(QString::fromStdString(item.getPassword()));
    query.addBindValue(QString::fromStdString(item.getURL()));
    query.addBindValue(QString::fromStdString(item.getNote()));

    if (!query.exec()) {
        qWarning() << "DatabaseManager::insertItem failed:" << query.lastError().text();
        if (openedHere) close();
        return 0;
    }

    QVariant lastId = query.lastInsertId();
    int newId = (lastId.isValid() ? lastId.toInt() : 0);


    if (openedHere) close();
    return newId;
}

bool DatabaseManager::updateItemById(int id, const Item &item) {
    if (!open()) return false;

    QSqlQuery q;
    q.prepare("UPDATE items SET title = ?, username = ?, password = ?, url = ?, note = ? WHERE id = ?");
    q.addBindValue(QString::fromStdString(item.getTitle()));
    q.addBindValue(QString::fromStdString(item.getUsername()));
    q.addBindValue(QString::fromStdString(item.getPassword()));
    q.addBindValue(QString::fromStdString(item.getURL()));
    q.addBindValue(QString::fromStdString(item.getNote()));
    q.addBindValue(id);

    bool ok = q.exec();
    if (!ok) qWarning() << q.lastError().text();
    close();
    return ok;
}

bool DatabaseManager::deleteItemById(const User& user, int id, const Item& item) {
    bool openedHere = false;
    if (!m_db.isOpen()) {
        if (!open()) return false;
        openedHere = true;
    }

    QSqlQuery query;

    int uId = getUserId(user.getUsername());

    query.prepare("DELETE FROM items WHERE id = ? AND user_id = ?");
    query.addBindValue(id);
    query.addBindValue(uId);

    if (!query.exec()) {
        qWarning() << "DatabaseManager::deleteItemById failed:" << query.lastError().text();
        if (openedHere) close();
        return false;
    }

    if (openedHere) close();
    return true;
}

DatabaseManager::LockoutState DatabaseManager::getLockoutState(const std::string& login_id) {
    LockoutState state;
    bool openedHere = false;
    if (!m_db.isOpen()) {
        if (!open()) return state;
        openedHere = true;
    }

    QSqlQuery query;
    query.prepare("SELECT failed_login_attempts, lockout_until FROM users WHERE login_id = ?");
    query.addBindValue(QString::fromStdString(login_id));

    if (!query.exec()) {
        qWarning() << "DatabaseManager::getLockoutState failed:" << query.lastError().text();
        if (openedHere) close();
        return state;
    }

    if (query.next()) {
        state.failedAttempts = query.value(0).toInt();
        QString lockoutTimeStr = query.value(1).toString();
        state.lockoutUntil = QDateTime::fromString(lockoutTimeStr, Qt::ISODate);
    }

    if (openedHere) close();
    return state;
}
bool DatabaseManager::updateFailedLoginAttempts(const std::string& login_id, int newAttempts) {
    bool openedHere = false;
    if (!m_db.isOpen()) {
        if (!open()) return false;
        openedHere = true;
    }

    QSqlQuery query;
    query.prepare("UPDATE users SET failed_login_attempts = ? WHERE login_id = ?");
    query.addBindValue(newAttempts);
    query.addBindValue(QString::fromStdString(login_id));

    if (!query.exec()) {
        qWarning() << "DatabaseManager::updateFailedLoginAttempts failed:" << query.lastError().text();
        if (openedHere) close();
        return false;
    }

    if (openedHere) close();
    return true;
}

bool DatabaseManager::setLockoutTime(const std::string& login_id, const QDateTime& lockout_until) {
    bool openedHere = false;
    if (!m_db.isOpen()) {
        if (!open()) return false;
        openedHere = true;
    }

    QSqlQuery query;
    query.prepare("UPDATE users SET lockout_until = ? WHERE login_id = ?");
    query.addBindValue(lockout_until.toString(Qt::ISODate));
    query.addBindValue(QString::fromStdString(login_id));

    if (!query.exec()) {
        qWarning() << "DatabaseManager::setLockoutTime failed:" << query.lastError().text();
        if (openedHere) close();
        return false;
    }

    if (openedHere) close();
    return true;

}
bool DatabaseManager::resetLockoutState(const std::string& login_id) {
    bool openedHere = false;
    if (!m_db.isOpen()) {
        if (!open()) return false;
        openedHere = true;
    }

    QSqlQuery query;
    query.prepare("UPDATE users SET failed_login_attempts = 0, lockout_until = NULL WHERE login_id = ?");
    query.addBindValue(QString::fromStdString(login_id));

    if (!query.exec()) {
        qWarning() << "DatabaseManager::resetLockoutState failed:" << query.lastError().text();
        if (openedHere) close();
        return false;
    }

    if (openedHere) close();
    return true;

}

std::vector<Item> DatabaseManager::getItemsForUser(const User& user) {
    std::vector<Item> items;
    if (!open()) return items;

    QSqlQuery query;

    int id = getUserId(user.getUsername());

    query.prepare("SELECT * FROM items WHERE user_id = ?");
    query.addBindValue(id);

    if (!query.exec()) {
        qWarning() << "DatabaseManager::getItemsForUser failed:" << query.lastError().text();
        close();
        return items;
    }

    while (query.next()) {
        // Indexes: 0=id, 1=user_id, 2=title, 3=username, 4=password, 5=url, 6=notes
        int id = query.value(0).toInt();
        std::string title = query.value(2).toString().toStdString();
        std::string username = query.value(3).toString().toStdString();
        std::string password = query.value(4).toString().toStdString();
        std::string url = query.value(5).toString().toStdString();
        std::string note = query.value(6).toString().toStdString();

        Item item(id, title, username, password, url, note);
        items.push_back(item);
    }

    close();
    return items;
}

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
