#include "usermanager.h"

#include <iostream>
#include <optional>
#include <stdexcept>

/*
  NOTES:
  - This file expects DatabaseManager to provide:
      bool insertUser(const User& u);
      std::optional<User> getUser(const std::string& username);
      std::optional<User> getUserById(int id);
      bool updateUser(const User& u);
      bool deleteUserByUsername(const std::string& username);
    If your DatabaseManager.h uses different function names/signatures, adapt the calls below.
  - EncryptionManager exposes:
      std::string hashMasterPassword(const std::string& plaintext);
      bool verifyMasterPassword(const std::string& storedHash, const std::string& attempt);
      std::string generateKdfSalt();
      std::string deriveKeyFromMasterPasswordB64(const std::string& password, const std::string& kdfSaltB64);
    Note: verifyMasterPassword currently returns the raw libsodium return (0 on success).
*/

//Constructor
UserManager::UserManager(DatabaseManager* dbManager, EncryptionManager* encManager)
    : db_(dbManager), enc_(encManager), currentUser_(nullptr)
{
    if (!db_ || !enc_) throw std::invalid_argument("DatabaseManager and EncryptionManager pointers are required");
}


std::shared_ptr<User> UserManager::createUser(const std::string& username, const std::string& masterPassword) {
    if (username.empty() || masterPassword.empty()) {
        std::cerr << "Username and password required\n";
        return nullptr;
    }

    // Check if username already exists
    if (db_->getUser(username).has_value()) {
        std::cerr << "User already exists\n";
        return nullptr;
    }

    // Build user
    User u;
    u.username = username;
    u.lockoutDuration = 0;

    // Hash master password via EncryptionManager
    u.masterHash_ = enc_->hashMasterPassword(masterPassword);

    // Generate a KDF salt and derive a transient key for in-memory use.
    const std::string kdfSaltB64 = enc_->generateKdfSalt();
    try {
        u.keyB64_ = enc_->deriveKeyFromMasterPasswordB64(masterPassword, kdfSaltB64);
    } catch (const std::exception &e) {
        std::cerr << "KDF derive failed: " << e.what() << "\n";
        return nullptr;
    }

    // Persist using DB
    if (!db_->insertUser(u)) {
        std::cerr << "Database insert failed\n";
        // clear transient key
        u.keyB64_.clear();
        return nullptr;
    }

    // Re-fetch persisted user (to obtain assigned id and canonical stored fields).
    // DB method name: getUser(username)
    auto dbUser = db_->getUser(username);
    if (!dbUser.has_value()) {
        std::cerr << "Inserted but failed to fetch inserted user\n";
        // clear transient key
        u.keyB64_.clear();
        return nullptr;
    }

    // Set current user and cache transient key for this runtime session
    currentUser_ = std::make_shared<User>(dbUser.value());
    currentUserKeyB64_ = u.keyB64_; // in-memory only

    // If you want persistent ability to re-derive key later, persist kdfSaltB64 in DB and store it in User (add field)
    return currentUser_;
}

bool UserManager::deleteUser(const std::string& username) {
    // Check existence
    auto dbUser = db_->getUser(username);
    if (!dbUser.has_value()) return false;

    // Ask DB to delete by username. The DB function name used below is deleteUserByUsername.
    // If your DB exposes a different name, adjust accordingly.
    if (!db_->deleteUserByUsername(username)) return false;

    if (currentUser_ && currentUser_->username == username) {
        // clear in-memory sensitive state
        currentUser_.reset();
        currentUserKeyB64_.clear();
    }
    return true;
}

bool UserManager::setMasterPassForUser(const std::string& username, const std::string& masterPassword) {
    if (username.empty() || masterPassword.empty()) return false;

    auto dbUser = db_->getUser(username);
    if (!maybe.has_value()) return false;

    User updated = dbUser.value();
    // Use EncryptionManager to hash
    updated.masterHash_ = enc_->hashMasterPassword(masterPassword);

    // We do not store the transient derived key in DB, Clear
    updated.keyB64_.clear();

    // Persist updated hash
    if (!db_->updateUser(updated)) return false;

    // Refresh currentUser_ if it matches username
    if (currentUser_ && currentUser_->username == username) {
        currentUser_ = std::make_shared<User>(updated);
        currentUserKeyB64_.clear();
    }
    return true;
}

bool UserManager::changeMasterPass(const std::string& oldPassword, const std::string& newPassword) {
    if (!currentUser_) {
        std::cerr << "No current user set\n";
        return false;
    }

    bool verified = !enc_->verifyMasterPassword(currentUser_->masterHash_, oldPassword);
    if (!verified) {
        std::cerr << "Old password mismatch\n";
        return false;
    }

    // Prepare updated record
    User updated = *currentUser_;
    updated.masterHash_ = enc_->hashMasterPassword(newPassword);
    updated.keyB64_.clear();

    if (!db_->updateUser(updated)) {
        std::cerr << "changeMasterPass: DB update failed\n";
        return false;
    }

    // Refresh current user and clear cached transient key (if any)
    currentUser_ = std::make_shared<User>(updated);
    currentUserKeyB64_.clear();
    return true;
}

int UserManager::computeUserLockout(const std::string& username) const {
    auto dbUser = db_->getUser(username);
    if (!dbUser.has_value()) return 0;
    const User &u = dbUser.value();

    //Extend when authentication manger is implemented
    return (u.lockoutDuration > 0) ? u.lockoutDuration : 0;
}

std::optional<int> UserManager::getUserId(const std::string& username) const {
    auto dbUser = db_->getUser(username);
    if (!dbUser.has_value()) return std::nullopt;
    return dbUser->id;
}

std::optional<std::string> UserManager::getUsername(int id) const {
    auto dbUser = db_->getUserById(id);
    if (!dbUser.has_value()) return std::nullopt;
    return dbUser->username;
}

std::optional<std::string> UserManager::getHashedPassByUsername(const std::string& username) const {
    auto dbUser = db_->getUser(username);
    if (!dbUser.has_value()) return std::nullopt;
    return dbUser->masterHash_;
}

std::optional<std::string> UserManager::getHashedPassById(int id) const {
    auto dbUser = db_->getUserById(id);
    if (!dbUser.has_value()) return std::nullopt;
    return dbUser->masterHash_;
}

// Helper functions
bool UserManager::persistNewUser(User& u) {
    // DB insertUser returns bool, use to re-fetch inserted user.
    if (!db_->insertUser(u)) return false;
    auto dbUser = db_->getUser(u.username);
    if (!dbUser.has_value()) return false;
    u = dbUser.value();
    return true;
}

bool UserManager::persistUpdatedUser(const User& u) {
    return db_->updateUser(u);
}
