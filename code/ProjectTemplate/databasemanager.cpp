#include "databasemanager.h"


DatabaseManager::DatabaseManager(const QString& path)
    : m_db(QSqlDatabase::addDatabase("QSQLITE"))
{
    // This line is correct as 'path' is already a QString
    m_db.setDatabaseName(path);
}

DatabaseManager::~DatabaseManager() {
    close();
}

bool DatabaseManager::open() {
    if (m_db.open()) return true;
    qWarning() << "DatabaseManager::open failed:" << m_db.lastError().text();
    return false;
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
                         "attempts INTEGER NOT NULl DEFAULT 0);");

    if(!ok) qWarning() << "Failed to create users table:" << query.lastError().text();

    ok = query.exec("CREATE TABLE IF NOT EXISTS items "
                    "(id INTEGER PRIMARY KEY AUTOINCREMENT, "
                    "user_id INTEGER, title TEXT, "
                    "username TEXT, password TEXT, "
                    "url TEXT, notes TEXT, "
                    "FOREIGN KEY(user_id) REFERENCES users(id));");
    if(!ok) qWarning() << "Failed to create items table:" << query.lastError().text();

    return ok;
}



bool DatabaseManager::insertUser(const User& user) {
    if (!open()) return false;

    QSqlQuery query;
    query.prepare("INSERT INTO users (username, hashed_password) VALUES (?, ?)");

    query.addBindValue(QString::fromStdString(user.getUsername()));
    query.addBindValue(QString::fromStdString(user.getMasterHash()));
    query.addBindValue(user.getAttempts());

    if (!query.exec()) {
        qWarning() << "DatabaseManager::insertUser failed:" << query.lastError().text();
        return false;
    }
    close();
    return true;
}

// User methods
std::optional<User> DatabaseManager::getUser(const std::string& login_id) {
    if (!open()) return std::nullopt;

    QSqlQuery query;
    query.prepare("SELECT username, hashed_password, attempts FROM users WHERE login_id = ?");
    query.addBindValue(QString::fromStdString(login_id));

    if (!query.exec()) {
        qWarning() << "DatabaseManager::getUser query failed:" << query.lastError().text();
        close();
        return std::nullopt;
    }

    User user;
    if (query.next()) {
        user.setUsername(query.value(1).toString().toStdString());
        user.setMasterHash(query.value(2).toString().toStdString());
        user.setAttempts(query.value(3).toInt());
        user.setLocked(query.value(4).toBool());
    }

    close();
    return user;
}

int DatabaseManager::getUserId(const std::string& login_id) {
    if (!open()) return 0;

    QSqlQuery query;

    query.prepare("SELECT id FROM users WHERE username = ?");
    query.addBindValue(QString::fromStdString(login_id));

    if (query.next()) {
        return query.value(1).toInt();
    }

    return 0;
}
// bool deleteUser(const std::string& username);

// Item Methods
bool DatabaseManager::insertItem(const User& user, const Item& item) {
    if (!open()) return false;

    QSqlQuery query;

    int id = getUserId(user.getUsername());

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
        return false;
    }


    close();
    return true;
}

bool DatabaseManager::deleteItem(const User& user, const Item& item) {
    QSqlQuery query;

    int id = getUserId(user.getUsername());
    std::string title = item.getTitle();

    query.prepare("DELETE FROM items WHERE user_id = ?, title = ?");
    query.addBindValue(id);
    query.addBindValue(QString::fromStdString(title));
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
        std::string title = query.value(2).toString().toStdString();
        std::string username = query.value(3).toString().toStdString();
        std::string password = query.value(4).toString().toStdString();
        std::string url = query.value(5).toString().toStdString();
        std::string note = query.value(6).toString().toStdString();

        Item item(title, username, password, url, note);
        items.push_back(item);
    }

    close();
    return items;
}

std::vector<std::string> getUsernames();

std::vector<std::string> getAllCredentials();

std::vector<Item> searchByTitle();
