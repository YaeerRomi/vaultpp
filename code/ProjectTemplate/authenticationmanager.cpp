#include "authenticationmanager.h"

#include "databasemanager.h"
#include "encryptionmanager.h"
#include "applicationcontext.h"
#include "user.h"
#include <iostream>
#include <algorithm>

AuthenticationManager::AuthenticationManager(DatabaseManager* db, EncryptionManager* enc, ApplicationContext* ctx)
    : m_db(db), m_enc(enc), m_ctx(ctx)
{ }

AuthenticationManager::LoginResult AuthenticationManager::isValidLogin(const std::string &username, const std::string &password) {
    LoginResult result;

    // Need both DB and EncryptionManager available
    if (!m_db || !m_enc) {
        result.message = "Internal error: services unavailable.";
        return result;
    }

    // Load user from DB
    auto optUser = m_db->getUser(username);
    if (!optUser.has_value()) {
        result.message = "Invalid credentials.";
        return result;
    }
    const User &user = *optUser;

    auto now = QDateTime::currentDateTime();
    auto state = m_db->getLockoutState(username);

    if (state.lockoutUntil.isValid() && now < state.lockoutUntil) { // Currently locked out
        result.lockedOut = true;
        result.lockoutSecondsRemaining = static_cast<int>(now.secsTo(state.lockoutUntil));
        result.message = "Account locked. Try again in " + std::to_string(result.lockoutSecondsRemaining) + " seconds.";
        return result;
    }

    if (state.lockoutUntil.isValid() && now >= state.lockoutUntil) {
        m_db->resetLockoutState(username); // Expired lockout, reset
        state.failedAttempts = 0;
        state.lockoutUntil = QDateTime();
    }

    if (m_enc->verifyMasterPassword(user.getMasterHash(), password)) {
        // Successful login
        m_db->resetLockoutState(username);

        if (m_ctx) {
            m_ctx->setCurrentUser(user);
        }

        result.success = true;
        result.message = "Login successful.";
        int maxAttempts = m_ctx ? m_ctx->getMaxLoginAttemps() : 0;
        result.attemptsRemaining = maxAttempts;
        return result;
    }

    // Failed login
    return handleFailedLoginAttempt(username,
                                    state.failedAttempts,
                                    now,
                                    user.getLockoutSeconds());
}

AuthenticationManager::LoginResult AuthenticationManager::handleFailedLoginAttempt(const std::string& username,
                                                                                   int currentAttempts,
                                                                                   const QDateTime& now,
                                                                                   int persistedLockoutSeconds) {
    LoginResult result;
    int attempts = currentAttempts + 1;
    m_db->updateFailedLoginAttempts(username, attempts);

    int maxAttempts = m_ctx ? m_ctx->getMaxLoginAttemps() : 3;
    int lockoutSeconds = persistedLockoutSeconds > 0
            ? persistedLockoutSeconds
            : (m_ctx ? m_ctx->getLockoutSeconds() : 60);

    if (attempts >= maxAttempts) {
        QDateTime lockoutUntil = now.addSecs(lockoutSeconds);
        m_db->setLockoutTime(username, lockoutUntil);
        result.lockedOut = true;
        result.lockoutSecondsRemaining = lockoutSeconds;
        result.message = "Too many attempts. Account locked for " + std::to_string(lockoutSeconds) + " seconds.";
        result.attemptsRemaining = 0;
        return result;
    }
    result.attemptsRemaining = std::max(0, maxAttempts - attempts);
    result.message = "Invalid credentials. " + std::to_string(result.attemptsRemaining) + " attempt(s) remaining.";
    return result;
}
