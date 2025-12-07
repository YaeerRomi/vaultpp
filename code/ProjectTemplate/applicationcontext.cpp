#include "applicationcontext.h"

ApplicationContext::ApplicationContext(const User& user)
    : currentUser(user),
    maxLoginAttempts(3),
    lockoutSeconds(900)
{}

std::optional<User> ApplicationContext::getCurrentUser() const {return currentUser;}

void ApplicationContext::setCurrentUser(const User& user) {
    currentUser = user;
}

int ApplicationContext::getMaxLoginAttemps() const {return maxLoginAttempts;}

int ApplicationContext::getLockoutSeconds() const {return lockoutSeconds;}
