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
#include "credential.h"

class DatabaseManager
{
public:
    DatabaseManager();

    void createTables();

    bool insertUser(User user);

    std::optional<User> getUser(std::string userID);

    bool insertCredentials(Credential cred);

    Credential getCredential();

    std::vector<std::string> getUsernames();

    std::vector<std::string> getAllCredentials();

    std::vector<Credential> searchByTitle();

private:
    QSqlDatabase db_;
    QString dbPath_;

};

#endif // DATABASEMANAGER_H
