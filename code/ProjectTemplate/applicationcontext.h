#ifndef APPLICATIONCONTEXT_H
#define APPLICATIONCONTEXT_H

#include "user.h"

class ApplicationContext
{
private:
    int maxLoginAttempts{3};
    int lockoutSeconds{60};


public:
    User currentUser;

    ApplicationContext() = default;
    explicit ApplicationContext(const User& user);

    User getCurrentUser();

    int getMaxLoginAttemps() const;

    int getLockoutSeconds() const;
};

#endif // APPLICATIONCONTEXT_H
