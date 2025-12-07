#include "applicationcontext.h"

ApplicationContext::ApplicationContext(const User& user)
    : currentUser(user),
    maxLoginAttempts(3),
    lockoutSeconds(60)
{}

std::optional<User> ApplicationContext::getCurrentUser() const {return currentUser;}

void ApplicationContext::setCurrentUser(const User& user) {
    currentUser = user;
}

void ApplicationContext::clearCurrentUser() {
    currentUser = User{};
}

void ApplicationContext::setLockoutSeconds(int seconds) {
    currentUser.setLockoutSeconds(seconds);
}

int ApplicationContext::getMaxLoginAttemps() const {return maxLoginAttempts;}

int ApplicationContext::getLockoutSeconds() const {return currentUser.getLockoutSeconds();}
