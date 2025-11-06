#ifndef USERMANAGER_H
#define USERMANAGER_H

#include "user.h"
#include "item.h"
#include "applicationcontext.h"
#include <optional>
#include <string>
#include <memory>

class DatabaseManager;
class EncryptionManager;

class UserManager {
public:
    UserManager(DatabaseManager* db = nullptr, EncryptionManager* enc = nullptr, ApplicationContext& ctx);

    // lifecycle & behaviour
    bool LoadUser(const User &user);
    //bool DeleteUser(const std::string &username);
    bool CreateUser(const std::string &username, const std::string &masterPassword);

    // simplified lockout: increments attempts and marks 'locked' on user when threshold reached
    void ComputeUserLockout(const std::string &username);

    // current-user accessors
    void setCurrentUser(const std::string &username);
    std::optional<User> getCurrentUser() const;

    // small config
    void setMaxLoginAttempts(int n);
    void setLockoutSeconds(int seconds);

    void addItemtoList(Item &newItem);

private:
    DatabaseManager* m_db{nullptr};
    EncryptionManager* m_enc{nullptr};
    ApplicationContext& ctx_;

    // in-memory current user (kept small)
    std::optional<User> m_currentUser;

    // config
    int m_maxAttempts{3};
    int m_lockoutSeconds{5};
};


#endif // USERMANAGER_H
