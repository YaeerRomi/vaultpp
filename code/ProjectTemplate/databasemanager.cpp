#include "databasemanager.h"

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>


DatabaseManager::DatabaseManager() {}

void CreateTables();

bool InsertUser(User user);

std::optional<User> GetUser(std::string userID);

bool InsertCredentials(Credential cred);

Credential GetCredential();

std::vector<std::string> GetUsernames();

std::vector<std::string> GetAllCredentials();

std::vector<Credential> SearchByTitle();
