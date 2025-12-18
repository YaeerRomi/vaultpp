/**
 * authenticationmanager.cpp
 * * Implementation of login logic.
 * * Key Logic:
 * - "Check Lockout" happens BEFORE "Verify Password" to mitigate brute-force attacks.
 * - Failed attempts are tracked in the database to persist across app restarts.
 * - Lockout duration is pulled from the user's specific settings.
 */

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

    // Safety check: Ensure dependent services are available
    if (!db_ || !enc_) {
        result.message = "Internal error: services unavailable.";
        return result;
    }

    // 1. Check if user exists in the DB
    auto opt_user = db_->getUser(username);
    if (!opt_user.has_value()) {
        result.message = "Invalid credentials.";
        return result;
    }
    const User &user = *opt_user;

    // 2. Check Lockout Status
    auto now = QDateTime::currentDateTime();
    auto state = db_->getLockoutState(username);

    // If a lockout time is set and we haven't passed it yet -> Deny Access
    if (state.lockout_until.isValid() && now < state.lockout_until) { // Currently locked out
        result.locked_out = true;
        result.lockout_seconds_remaining = static_cast<int>(now.secsTo(state.lockout_until));
        result.message = "Account locked. Try again in " + std::to_string(result.lockout_seconds_remaining) + " seconds.";
        return result;
    }

    // If lockout time was set but has passed -> Reset the lock
    if (state.lockout_until.isValid() && now >= state.lockout_until) {
        db_->resetLockoutState(username); // Expired lockout, reset
        state.failed_attempts = 0;
        state.lockout_until = QDateTime();
    }

    // 3. Verify Password
    if (enc_->verifyMasterPassword(user.getMasterHash(), password)) {
        // --- Success Path ---
        db_->resetLockoutState(username);

        // Populate the global context with the logged-in user
        if (ctx_) {
            ctx_->setCurrentUser(user);
        }

        result.success = true;
        result.message = "Login successful.";
        int max_attempts = ctx_ ? ctx_->getMaxLoginAttempts() : 0;
        result.attempts_remaining = max_attempts;
        return result;
    }

    // --- Failure Path ---
    // Handle logic for incrementing attempts and setting new lockout times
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

    // Update DB with new attempt count
    db_->updateFailedLoginAttempts(username, attempts);

    // Get policy settings (defaulting to 3 attempts if context is missing)
    int max_attempts = ctx_ ? ctx_->getMaxLoginAttempts() : 3;

    // Use user-specific lockout time if available, otherwise default to 60s
    int lockout_seconds = persisted_lockout_seconds > 0
            ? persisted_lockout_seconds
            : (ctx_ ? ctx_->getLockoutSeconds() : 60);

    // Check if limit reached
    if (attempts >= max_attempts) {
        QDateTime lockout_until = now.addSecs(lockout_seconds);
        db_->setLockoutTime(username, lockout_until);

        result.locked_out = true;
        result.lockout_seconds_remaining = lockout_seconds;
        result.message = "Too many attempts. Account locked for " + std::to_string(lockout_seconds) + " seconds.";
        result.attempts_remaining = 0;
        return result;
    }

    // Allow retry
    result.attempts_remaining = std::max(0, max_attempts - attempts);
    result.message = "Invalid credentials. " + std::to_string(result.attempts_remaining) + " attempt(s) remaining.";
    return result;
}
