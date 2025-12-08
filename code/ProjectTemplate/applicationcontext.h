#ifndef APPLICATIONCONTEXT_H
#define APPLICATIONCONTEXT_H

#include <optional>

#include "user.h"

class ApplicationContext {

public:
    ApplicationContext() = default;
    explicit ApplicationContext(const User& user);

    // Setters
    void setCurrentUser(const User& user);
    void clearCurrentUser();
    void setLockoutSeconds(int seconds);

    // Getters
    std::optional<User> getCurrentUser() const;

    int getMaxLoginAttempts() const;
    int getLockoutSeconds() const;

private:
    User current_user_{};
    int max_login_attempts_{3};
    int lockout_seconds_{60};
};

#endif // APPLICATIONCONTEXT_H
