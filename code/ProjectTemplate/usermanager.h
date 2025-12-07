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
    //bool DeleteUser(const std::string &username);
    bool CreateUser(const std::string &username, const std::string &masterPassword);
    void addItemToUser(const Item &item);
    void updateItemInUser(const Item &item);
    void removeItemInUser(const Item &item);

    bool changeMasterPassword(const std::string &masterPassword, const std::string &newMasterPassword);

    // void removeItemFromUser(int itemId);

    //void ComputeUserLockout(const std::string &username);

    //void setMaxLoginAttempts(int n);
    //void setLockoutSeconds(int seconds);

    bool addItemtoList(Item &newItem);

private:
    DatabaseManager* m_db{nullptr};
    EncryptionManager* m_enc{nullptr};
    ApplicationContext& m_ctx;

    // config
    //int m_maxAttempts;
    //int m_lockoutSeconds;
};


#endif // USERMANAGER_H
