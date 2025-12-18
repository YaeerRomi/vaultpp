#ifndef ITEMMANAGER_H
#define ITEMMANAGER_H

#include "item.h"
#include "user.h"

// Forward declarations to reduce compilation dependencies
class DatabaseManager;
class EncryptionManager;
class UserManager;

/**
 * @brief The ItemManager class manages the lifecycle of Items.
 *
 * It handles:
 * 1. Encrypting data before saving to the DB.
 * 2. Decrypting data when loading from the DB.
 * 3. Syncing changes to the in memory User object.
 */
class ItemManager {

public:
    // Constructor requires the current user and pointers to the necessary service managers.
    explicit ItemManager(User& cur, DatabaseManager* db = nullptr, EncryptionManager* enc = nullptr, UserManager* user_manager = nullptr);

    // CRUD Methods

    // Adds a new item: Encrypts password -> Saves to DB -> Updates User object. Returns the new ID.
    int addItem(const Item& item);

    // Deletes an item: Removes from DB -> Removes from User object.
    bool deleteItem(const Item& item);

    // Updates an item: Encrypts new password -> Updates DB -> Updates User object.
    bool updateItem(const Item& item);

    // Loads all items for the current user from the DB and decrypts them.
    bool loadItems();

private:
    // Reference to the currently logged-in user
    User& cur_;

    // Handle to database operations
    DatabaseManager* db_{nullptr};

    // Handle to encryption/decryption operations
    EncryptionManager* enc_{nullptr};

    // Handle to user management operations
    UserManager* user_{nullptr};
};

#endif // ITEMMANAGER_H
