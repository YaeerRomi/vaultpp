#ifndef APPLICATIONCONTEXT_H
#define APPLICATIONCONTEXT_H

#include <optional>

#include "user.h"

/**
 * @brief The ApplicationContext class holds global runtime state.
 *
 * It is primarily used to store the currently logged-in User object.
 * This allows different parts of the application (like the VaultController
 * or MainWindow) to access the current user's data without passing it
 * around manually in every function call.
 */
class ApplicationContext {

public:
    ApplicationContext() = default;
    explicit ApplicationContext(const User& user);

    // --- Session Management ---

    /**
     * @brief Sets the currently authenticated user for this session.
     */
    void setCurrentUser(const User& user);

    /**
     * @brief Logs the user out by clearing the session data.
     */
    void clearCurrentUser();

    /**
     * @brief Updates the lockout duration setting for the current user.
     */
    void setLockoutSeconds(int seconds);

    // --- Getters ---

    /**
     * @brief Returns the current user if one is logged in.
     */
    std::optional<User> getCurrentUser() const;

    /**
     * @brief Returns the global maximum login attempts allowed (Default: 3).
     */
    int getMaxLoginAttempts() const;

    /**
     * @brief Returns the lockout duration from the current user's settings.
     */
    int getLockoutSeconds() const;

private:
    User current_user_{};
    int max_login_attempts_{3};
    int lockout_seconds_{60};
};

#endif // APPLICATIONCONTEXT_H
