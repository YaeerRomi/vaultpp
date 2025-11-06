#ifndef AUTHENTICATIONMANAGER_H
#define AUTHENTICATIONMANAGER_H

#include <string>

class DatabaseManager;
class EncryptionManager;

class AuthenticationManager {
public:
    AuthenticationManager(DatabaseManager* db = nullptr, EncryptionManager* enc = nullptr);

    bool isValidLogin(const std::string &username, const std::string &password) const;

private:
    DatabaseManager* m_db{nullptr};
    EncryptionManager* m_enc{nullptr};
};

#endif // AUTHENTICATIONMANAGER_H
