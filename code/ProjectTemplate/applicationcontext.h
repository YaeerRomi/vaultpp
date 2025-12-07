#ifndef APPLICATIONCONTEXT_H
#define APPLICATIONCONTEXT_H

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

    int getMaxLoginAttemps() const;
    int getLockoutSeconds() const;

private:
    User currentUser{};
    int maxLoginAttempts{3};
    int lockoutSeconds{60};

};



#endif // APPLICATIONCONTEXT_H
