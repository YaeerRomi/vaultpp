#ifndef USERMANAGER_H
#define USERMANAGER_H

#include "user.h"
#include <memory>
#include <optional>
#include <string>

//Forward declarations for the managers used by UserManager.
class DatabaseManager;
class EncryptionManager;

class UserManager {
public:
    // Constructor: non-owning pointers to managers (must outlive UserManager).
    UserManager(DatabaseManager* dbManager, EncryptionManager* encManager);

    // Create a new user, persist via DatabaseManager, and set the created user as the current user. Returns pointer to created user (with DB-assigned id) or nullptr on failure.
    std::shared_ptr<User> createUser(const std::string& username, const std::string& masterPassword);

    // Delete a user by username. If the deleted user is the current user, clears the current user. Returns true on success.
    bool deleteUser(const std::string& username);

    // Set or reset the master password for a specific username (admin flow). Persists the hashed password via DatabaseManager.
    bool setMasterPassForUser(const std::string& username, const std::string& masterPassword);

    // Change the master password for the *current* user. Verifies oldPassword using EncryptionManager before updating to newPassword. Returns true on success.
    bool changeMasterPass(const std::string& oldPassword, const std::string& newPassword);

    // Compute lockout duration (seconds) for the specified username. Policy is a stub.
    int computeUserLockout(const std::string& username) const;

    //Getters used by AuthenticationManager / other components
    std::optional<int> getUserId(const std::string& username) const;
    std::optional<std::string> getUsername(int id) const;
    std::optional<std::string> getHashedPassByUsername(const std::string& username) const;
    std::optional<std::string> getHashedPassById(int id) const;

    // Access current in-memory user
    std::shared_ptr<User> getCurrentUser() const { return currentUser_; }

private:
    // Non-owning pointers to concrete managers
    DatabaseManager* db_;
    EncryptionManager* enc_;

    // Runtime state
    std::shared_ptr<User> currentUser_;
    // Cached key for current session (in-memory only)
    std::string currentUserKeyB64_;

    // Internal helpers
    bool persistNewUser(User& u);
    bool persistUpdatedUser(const User& u);
};

#endif // USERMANAGER_H
