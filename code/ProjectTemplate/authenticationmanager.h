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
        bool locked_out{false};
        int attempts_remaining{0};
        int lockout_seconds_remaining{0};
        std::string message;
    };

    AuthenticationManager(DatabaseManager* db = nullptr,
                          EncryptionManager* enc = nullptr,
                          ApplicationContext* ctx = nullptr);

    LoginResult isValidLogin(const std::string &username, const std::string &password);

private:
    DatabaseManager* db_{nullptr};
    EncryptionManager* enc_{nullptr};
    ApplicationContext* ctx_{nullptr};

    LoginResult handleFailedLoginAttempt(const std::string& username,
                                         int current_attempts,
                                         const QDateTime& now,
                                         int persisted_lockout_seconds);
    void resetUserLockout(const std::string& username);
};

#endif // AUTHENTICATIONMANAGER_H
