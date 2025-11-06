#include "authenticationmanager.h"

#include "databasemanager.h"
#include "encryptionmanager.h"
#include "user.h"
#include <iostream>

AuthenticationManager::AuthenticationManager(DatabaseManager* db, EncryptionManager* enc)
    : m_db(db), m_enc(enc)
{ }

bool AuthenticationManager::isValidLogin(const std::string &username, const std::string &password) const {
    //Need both DB and EncryptionManager available
    if (!m_db || !m_enc) return false;

    //Load user from DB
    auto optUser = m_db->getUser(username);
    if (!optUser.has_value()) return false;

    const User &user = *optUser;

    //Verify with EncryptionManager
    return m_enc->verifyMasterPassword(user.getMasterHash(), password);
}
