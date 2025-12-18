/**
 * applicationcontext.cpp
 * * Implementation of the runtime session state.
 * * Holds the 'current_user' object which contains the decryption key.
 * * Note: This object exists in memory; if the app crashes, this state is lost (secure).
 */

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
    // Update the setting within the user object itself so it remains consistent
    current_user_.setLockoutSeconds(seconds);
}

int ApplicationContext::getMaxLoginAttempts() const {return max_login_attempts_;}

int ApplicationContext::getLockoutSeconds() const {
    // Delegate to the user object to get their specific preference
    return current_user_.getLockoutSeconds();
}
