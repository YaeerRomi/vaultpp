#include "authenticationmanager.h"

#include "databasemanager.h"
#include "encryptionmanager.h"
#include "applicationcontext.h"
#include "user.h"
#include <algorithm>

AuthenticationManager::AuthenticationManager(DatabaseManager* db, EncryptionManager* enc, ApplicationContext* ctx)
    : db_(db), enc_(enc), ctx_(ctx)
{ }

AuthenticationManager::LoginResult AuthenticationManager::isValidLogin(const std::string &username, const std::string &password) {
    LoginResult result;

    // Need both DB and EncryptionManager available
    if (!db_ || !enc_) {
        result.message = "Internal error: services unavailable.";
        return result;
    }

    // Load user from DB
    auto opt_user = db_->getUser(username);
    if (!opt_user.has_value()) {
        result.message = "Invalid credentials.";
        return result;
    }
    const User &user = *opt_user;

    auto now = QDateTime::currentDateTime();
    auto state = db_->getLockoutState(username);

    if (state.lockout_until.isValid() && now < state.lockout_until) { // Currently locked out
        result.locked_out = true;
        result.lockout_seconds_remaining = static_cast<int>(now.secsTo(state.lockout_until));
        result.message = "Account locked. Try again in " + std::to_string(result.lockout_seconds_remaining) + " seconds.";
        return result;
    }

    if (state.lockout_until.isValid() && now >= state.lockout_until) {
        db_->resetLockoutState(username); // Expired lockout, reset
        state.failed_attempts = 0;
        state.lockout_until = QDateTime();
    }

    if (enc_->verifyMasterPassword(user.getMasterHash(), password)) {
        // Successful login
        db_->resetLockoutState(username);

        if (ctx_) {
            ctx_->setCurrentUser(user);
        }

        result.success = true;
        result.message = "Login successful.";
        int max_attempts = ctx_ ? ctx_->getMaxLoginAttempts() : 0;
        result.attempts_remaining = max_attempts;
        return result;
    }

    // Failed login
    return handleFailedLoginAttempt(username,
                                    state.failed_attempts,
                                    now,
                                    user.getLockoutSeconds());
}

AuthenticationManager::LoginResult AuthenticationManager::handleFailedLoginAttempt(const std::string& username,
                                                                                   int current_attempts,
                                                                                   const QDateTime& now,
                                                                                   int persisted_lockout_seconds) {
    LoginResult result;
    int attempts = current_attempts + 1;
    db_->updateFailedLoginAttempts(username, attempts);

    int max_attempts = ctx_ ? ctx_->getMaxLoginAttempts() : 3;
    int lockout_seconds = persisted_lockout_seconds > 0
            ? persisted_lockout_seconds
            : (ctx_ ? ctx_->getLockoutSeconds() : 60);

    if (attempts >= max_attempts) {
        QDateTime lockout_until = now.addSecs(lockout_seconds);
        db_->setLockoutTime(username, lockout_until);
        result.locked_out = true;
        result.lockout_seconds_remaining = lockout_seconds;
        result.message = "Too many attempts. Account locked for " + std::to_string(lockout_seconds) + " seconds.";
        result.attempts_remaining = 0;
        return result;
    }
    result.attempts_remaining = std::max(0, max_attempts - attempts);
    result.message = "Invalid credentials. " + std::to_string(result.attempts_remaining) + " attempt(s) remaining.";
    return result;
}
