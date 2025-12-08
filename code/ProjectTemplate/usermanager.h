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

class UserManager {
public:
    UserManager(ApplicationContext& ctx, DatabaseManager* db = nullptr, EncryptionManager* enc = nullptr);

    // lifecycle & behaviour
    bool LoadUser(const User &user);
    bool CreateUser(const std::string &username, const std::string &master_password);
    void addItemToUser(const Item &item);
    void updateItemInUser(const Item &item);
    void removeItemInUser(const Item &item);

    bool changeMasterPassword(const std::string &master_password, const std::string &new_master_password);

    void setLockoutSeconds(int seconds);

    bool addItemtoList(Item &new_item);

private:
    DatabaseManager* db_{nullptr};
    EncryptionManager* enc_{nullptr};
    ApplicationContext& ctx_;
};


#endif // USERMANAGER_H
