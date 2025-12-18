#ifndef VAULTCONTROLLER_H
#define VAULTCONTROLLER_H

#include <memory>
#include <optional>
#include <string>

#include "user.h"
#include "item.h"
#include "itemmanager.h"
#include "authenticationmanager.h"

class ApplicationContext;
class DatabaseManager;
class EncryptionManager;
class UserManager;

/**
 * @brief The VaultController class orchestrates the application's core logic.
 *
 * It serves as a facade, coordinating between the Database, Encryption,
 * and User Management services. The UI should primarily interact with this
 * controller rather than the low-level managers directly.
 */
class VaultController
{
public:
    VaultController(ApplicationContext* ctx,
                DatabaseManager* db,
                EncryptionManager* enc,
                AuthenticationManager* auth,
                UserManager* user_manager);

    /**
     * @brief Authenticates a user and initializes their session.
     * @return LoginResult containing success status or error message.
     */
    AuthenticationManager::LoginResult login(const std::string& username, const std::string& password);

    /**
     * @brief Registers a new user with the given credentials.
     */
    bool signup(const std::string& username, const std::string& password);

    /**
     * @brief Changes the master password and re-encrypts all user items.
     * @return True if the password change and re-encryption were successful.
     */
    bool changeMasterPassword(const std::string &current_pw, const std::string &new_pw);

    /**
     * @brief Updates the user's auto-lockout timer setting.
     */
    bool changeCurrentUserLockoutSeconds(int seconds);

    // --- CRUD Operations for Vault Items ---

    /**
     * @brief Encrypts and saves a new item to the vault.
     * @return The ID of the created item, or -1 on failure.
     */
    int createItem(const Item& item);
    bool updateItem(const Item& item);
    bool deleteItem(const Item& item);

    /**
     * @brief Reloads items from the database (e.g., after a sync).
     */
    bool reloadItems();

    /**
     * @brief Returns the currently logged-in user, if any.
     */
    std::optional<User> currentUser() const;

    /**
     * @brief Clears the current session and user data.
     */
    void logout();

private:
    void setWorkingUser(const User& user);
    void ensureItemManager();
    void syncContextFromWorkingUser();
    void refreshWorkingUserFromContext();

    ApplicationContext* ctx_{nullptr};
    DatabaseManager* db_{nullptr};
    EncryptionManager* enc_{nullptr};
    AuthenticationManager* auth_{nullptr};
    UserManager* user_{nullptr};
    std::unique_ptr<ItemManager> item_mgr_;
    std::optional<User> working_user_;
};

#endif // VAULTCONTROLLER_H
