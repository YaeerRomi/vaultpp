#include "usermanager.h"
#include <User.h>
#include <Credential.h>

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QDir>
#include <QDebug>
#include <vector>


UserManager::UserManager() {

}

void CreateTables();

bool InsertUser(User user);

std::optional<User> GetUser(std::string userID);

bool InsertCredentials(Credential cred);

Credential GetCredential();

std::vector<std::string> GetUsernames();

std::vector<std::string> GetAllCredentials();

std::vector<Credential> SearchByTitle();
