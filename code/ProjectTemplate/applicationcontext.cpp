#include "applicationcontext.h"

ApplicationContext::ApplicationContext(const User& user)
    : current_user_(user),
      max_login_attempts_(3),
      lockout_seconds_(60)
{}

std::optional<User> ApplicationContext::getCurrentUser() const {return current_user_;}

void ApplicationContext::setCurrentUser(const User& user) {
    current_user_ = user;
}

void ApplicationContext::clearCurrentUser() {
    current_user_ = User{};
}

void ApplicationContext::setLockoutSeconds(int seconds) {
    lockout_seconds_ = seconds;
    current_user_.setLockoutSeconds(seconds);
}

int ApplicationContext::getMaxLoginAttempts() const {return max_login_attempts_;}

int ApplicationContext::getLockoutSeconds() const {return current_user_.getLockoutSeconds();}
