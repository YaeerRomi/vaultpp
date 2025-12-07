#ifndef AUTHENTICATIONMANAGER_H
#define AUTHENTICATIONMANAGER_H

#include <string>
#include <QDateTime>

class DatabaseManager;
class EncryptionManager;
class ApplicationContext;

class AuthenticationManager {
public:
    struct LoginResult {
        bool success{false};
        bool lockedOut{false};
        int attemptsRemaining{0};
        int lockoutSecondsRemaining{0};
        std::string message;
    };

    AuthenticationManager(DatabaseManager* db = nullptr,
                          EncryptionManager* enc = nullptr,
                          ApplicationContext* ctx = nullptr);

    LoginResult isValidLogin(const std::string &username, const std::string &password);

private:
    DatabaseManager* m_db{nullptr};
    EncryptionManager* m_enc{nullptr};
    ApplicationContext* m_ctx{nullptr};

    LoginResult handleFailedLoginAttempt(const std::string& username,
                                         int currentAttempts,
                                         const QDateTime& now,
                                         int persistedLockoutSeconds);
    void resetUserLockout(const std::string& username);
};

#endif // AUTHENTICATIONMANAGER_H
