#include "applicationcontext.h"

ApplicationContext::ApplicationContext(const User& currentUser)
    : currentUser(currentUser),
    maxLoginAttempts(3),
    lockoutSeconds(60)
{}

User ApplicationContext::getCurrentUser() {return currentUser;}

int ApplicationContext::getMaxLoginAttemps() const {return maxLoginAttempts;}

int ApplicationContext::getLockoutSeconds() const {return maxLoginAttempts;}
