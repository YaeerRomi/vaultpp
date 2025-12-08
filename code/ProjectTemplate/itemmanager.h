#ifndef ITEMMANAGER_H
#define ITEMMANAGER_H

#include "item.h"
#include "user.h"

class DatabaseManager;
class EncryptionManager;
class UserManager;

class ItemManager {

public:
    explicit ItemManager(User& cur, DatabaseManager* db = nullptr, EncryptionManager* enc = nullptr, UserManager* user_manager = nullptr);

    // CRUD Methods
    int addItem(const Item& item);
    bool deleteItem(const Item& item);
    bool updateItem(const Item& item);
    bool loadItems();

private:
    User& cur_;
    DatabaseManager* db_{nullptr};
    EncryptionManager* enc_{nullptr};
    UserManager* user_{nullptr};
};

#endif // ITEMMANAGER_H
