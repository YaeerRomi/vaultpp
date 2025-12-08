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
class VaultController
{
public:
    VaultController(ApplicationContext* ctx,
                DatabaseManager* db,
                EncryptionManager* enc,
                AuthenticationManager* auth,
                UserManager* user_manager);

    AuthenticationManager::LoginResult login(const std::string& username, const std::string& password);
    bool signup(const std::string& username, const std::string& password);
    bool changeMasterPassword(const std::string &current_pw, const std::string &new_pw);
    bool changeCurrentUserLockoutSeconds(int seconds);

    int createItem(const Item& item);
    bool updateItem(const Item& item);
    bool deleteItem(const Item& item);
    bool reloadItems();

    std::optional<User> currentUser() const;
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
