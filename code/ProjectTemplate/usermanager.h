#ifndef USERMANAGER_H
#define USERMANAGER_H

#include "user.h"
#include "item.h"
#include <optional>
#include <string>
#include <memory>

class ApplicationContext;
class DatabaseManager;
class EncryptionManager;

/**
 * @brief The UserManager class handles the lifecycle and data persistence of User objects.
 *
 * It bridges the gap between the Database (persistence), Encryption (security),
 * and the ApplicationContext (current runtime state).
 */
class UserManager {
public:
    UserManager(ApplicationContext& ctx, DatabaseManager* db = nullptr, EncryptionManager* enc = nullptr);

    // --- Lifecycle & Authentication ---

    /**
     * @brief Loads a user from the database and sets them as the current session user.
     * @param user A partial user object (containing at least the username).
     * @return True if the user was found and successfully loaded into the context.
     */
    bool LoadUser(const User &user);

    /**
     * @brief Creates a new user, generates their security credentials, and saves to DB.
     * @param username The desired username (must be unique).
     * @param master_password The raw master password (will be hashed).
     * @return True if creation was successful, false if username exists or DB error.
     */
    bool CreateUser(const std::string &username, const std::string &master_password);

    // --- Item Management (Context Updates) ---
    // These methods update the item list in the CURRENT session user.

    void addItemToUser(const Item &item);
    void updateItemInUser(const Item &item);
    void removeItemInUser(const Item &item);
    bool addItemtoList(Item &new_item);

    // --- Security Updates ---

    /**
     * @brief Changes the user's master password.
     *
     * This process involves:
     * 1. Verifying the old password.
     * 2. Generating a new hash and salt.
     * 3. Deriving a new encryption key.
     * 4. Updating the database record.
     *
     * @return True if successful.
     */
    bool changeMasterPassword(const std::string &master_password, const std::string &new_master_password);

    /**
     * @brief Updates the auto-lock timeout setting in the context.
     */
    void setLockoutSeconds(int seconds);

private:
    DatabaseManager* db_{nullptr};
    EncryptionManager* enc_{nullptr};
    ApplicationContext& ctx_;
};


#endif // USERMANAGER_H
