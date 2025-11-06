#ifndef ITEMMANAGER_H
#define ITEMMANAGER_H

#include "item.h"
#include "user.h"

class DatabaseManager;
class EncryptionManager;
class UserManager;

class ItemManager {

public:
    explicit ItemManager(User& cur, DatabaseManager* db = nullptr, EncryptionManager* enc = nullptr, UserManager* uMgr = nullptr);

    // CRUD Methods
    bool addItem(const Item& item);
    bool deleteItem(const Item& item);
    bool editItem(const Item& prevItem, const Item& editedItem);
    bool loadItems();

private:
    User& cur_;
    DatabaseManager* db_;
    EncryptionManager* enc_;
    UserManager* uMgr_;
};

#endif // ITEMMANAGER_H
