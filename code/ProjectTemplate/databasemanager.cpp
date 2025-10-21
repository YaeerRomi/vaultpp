#include "databasemanager.h"


DatabaseManager::DatabaseManager() {


    QString appDataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(appDataDir);
    dbPath_ = appDataDir + "/vault.db";

    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE");
    db_.setDatabaseName(dbPath_);

    if (!db_.open()) {
        qCritical() << "Failed to open database:" << db_.lastError().text();
    } else {
        qInfo() << "Database opened at:" << dbPath_;
        createTables();
    }
}

void DatabaseManager::createTables() {
    QSqlQuery query;

    if(!query.exec(
        "CREATE TABLE IF NOT EXISTS users ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "login_id TEXT UNIQUE NOT NULL,"
        "hashed_password TEXT UNIQUE NOT NULL)"

            )) {

    }


    if(!query.exec(
        "CREATE TABLE IF NOT EXISTS credentials("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "user_id INTEGER NOT NULL,"
        "title TEXT NOT NULL,"
        "username TEXT,"
        "url TEXT,"
        "password TEXT,"
        "notes text,"
        "FOREIGN KEY(user_id) REFERENCES users(id) ON DELETE CASCADE)"
        )) {}

}



bool DatabaseManager::insertUser(User user) {
    QSqlQuery query;

    query.prepare("INSERT INTO users (username, hashed_password) VALUES (?, ?)");
    query.addBindValue("username");
    query.addBindValue("hashed12345");

}

std::optional<User> getUser(std::string userID);

bool insertCredentials(Credential cred);

Credential getCredential();

std::vector<std::string> getUsernames();

std::vector<std::string> getAllCredentials();

std::vector<Credential> searchByTitle();
