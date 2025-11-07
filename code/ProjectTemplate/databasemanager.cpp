#include "databasemanager.h"
#include <QDir>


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
                         "attempts INTEGER NOT NULl DEFAULT 0);");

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
    query.prepare("INSERT INTO users (login_id, hashed_password) VALUES (?, ?)");

    query.addBindValue(QString::fromStdString(user.getUsername()));
    query.addBindValue(QString::fromStdString(user.getMasterHash().c_str()));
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
    if (!open()) return std::nullopt;

    QSqlQuery query;
    query.prepare("SELECT login_id, hashed_password FROM users WHERE login_id = ?");
    query.addBindValue(QString::fromStdString(login_id));

    if (!query.exec()) {
        qWarning() << "DatabaseManager::getUser query failed:" << query.lastError().text();
        close();
        return std::nullopt;
    }

    std::optional<User> user;
    if (query.next()) {
        User tempUser;

        tempUser.setUsername(query.value(0).toString().toStdString());
        tempUser.setMasterHash(query.value(1).toString().toStdString());

        user = tempUser;
    }

    close();
    return user;
}

int DatabaseManager::getUserId(const std::string& login_id) {
    if (!open()) return 0;

    QSqlQuery query;

    query.prepare("SELECT id FROM users WHERE login_id = ?");
    query.addBindValue(QString::fromStdString(login_id));

    if (!query.exec()) {
        qWarning() << "DatabaseManager::getUserId query failed:" << query.lastError().text();
        close();
        return 0;
    }

    int id = 0;
    if (query.next()) {
        id =  query.value(0).toInt();
    }

    close();
    return id;
}
// bool deleteUser(const std::string& username);

// Item Methods
bool DatabaseManager::insertItem(const User& user, const Item& item) {
    if (!open()) return false;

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
        close();
        return false;
    }


    close();
    return true;
}

bool DatabaseManager::deleteItem(const User& user, const Item& item) {
    QSqlQuery query;

    int id = getUserId(user.getUsername());
    std::string title = item.getTitle();

    query.prepare("DELETE FROM items WHERE user_id =  ? AND title = ?");
    query.addBindValue(id);
    query.addBindValue(QString::fromStdString(title));

    if (!query.exec()) {
        qWarning() << "DatabaseManager::deleteItem failed:" << query.lastError().text();
        close();
        return false;
    }

    close();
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
