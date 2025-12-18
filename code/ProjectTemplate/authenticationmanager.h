#ifndef AUTHENTICATIONMANAGER_H
#define AUTHENTICATIONMANAGER_H

#include <string>
#include <QDateTime>

class DatabaseManager;
class EncryptionManager;
class ApplicationContext;

/**
 * @brief The AuthenticationManager class enforces login policies and security checks.
 *
 * Responsibilities:
 * - Verifying username/password combinations.
 * - Managing account lockouts (tracking failed attempts).
 * - Enforcing lockout durations.
 */
class AuthenticationManager {
public:

    /**
     * @brief Result structure returning detailed login status.
     * Used by the UI to display appropriate error messages (e.g., "Locked out for X seconds").
     */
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

    /**
     * @brief Attempts to log a user in.
     *
     * This method orchestrates the entire login flow:
     * 1. Checks if the user is currently locked out.
     * 2. Verifies the password using the EncryptionManager.
     * 3. Updates the database (resetting failures on success, incrementing on failure).
     * 4. Updates the ApplicationContext if login is successful.
     *
     * @param username The username provided.
     * @param password The plaintext password provided.
     * @return LoginResult struct with success status and messages.
     */
    LoginResult isValidLogin(const std::string &username, const std::string &password);

private:
    DatabaseManager* db_{nullptr};
    EncryptionManager* enc_{nullptr};
    ApplicationContext* ctx_{nullptr};

    /**
     * @brief Internal helper to calculate lockout logic when a password fails.
     */
    LoginResult handleFailedLoginAttempt(const std::string& username,
                                         int current_attempts,
                                         const QDateTime& now,
                                         int persisted_lockout_seconds);

    // Helper to clear lockout state
    void resetUserLockout(const std::string& username);
};

#endif // AUTHENTICATIONMANAGER_H
