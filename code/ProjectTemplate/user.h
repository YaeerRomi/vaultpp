#ifndef USER_H
#define USER_H

#include "item.h"
#include <string>
#include <vector>

class User {
public:
    User() = default;
    User(std::string username, std::string master_hash, std::string salt);

    // getters
    const std::string& getUsername() const;
    const std::string& getMasterHash() const;
    const std::string& getKdfSalt() const;
    const std::string& getKey() const;
    const std::vector<Item>& getItems() const;
    int getLockoutSeconds() const;

    // setters
    void setUsername(const std::string& username);
    void setMasterHash(const std::string& hash);
    void setKdfSalt(const std::string& salt);
    void setKey(const std::string& key);
    void setItems(const std::vector<Item>& items);
    void setLockoutSeconds(int seconds);

private:
    std::string username_;
    std::string master_hash_;
    std::string kdf_salt_;
    std::string key_;
    std::vector<Item> items_;
    int lockout_seconds_{60};
};


#endif // USER_H
