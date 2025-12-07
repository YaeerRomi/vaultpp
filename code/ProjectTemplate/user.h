#ifndef USER_H
#define USER_H

#include "item.h"
#include <string>
#include <vector>

class User {
public:
    User() = default;
    User(std::string username, std::string masterHash, std::string salt);

    // getters
    const std::string& getUsername() const;
    const std::string& getMasterHash() const;
    const std::string& getKdfSalt() const;
    const std::string& getKey() const;
    int getAttempts() const;
    bool getLocked() const;
    const std::vector<Item>& getItems() const;
    int getLockoutSeconds() const;

    // setters
    void setUsername(const std::string& u);
    void setMasterHash(const std::string& h);
    void setKdfSalt(const std::string& s);
    void setKey(const std::string& k);
    void setAttempts(int a);
    void setLocked(bool l);
    void setItems(const std::vector<Item>& items);
    void setLockoutSeconds(int s);

private:
    std::string m_username;
    std::string m_masterHash;
    std::string m_kdfSalt;
    std::string m_key;
    int m_attempts{0};
    bool m_locked{false};
    std::vector<Item> m_items;
    int m_lockoutSeconds{60};
};


#endif // USER_H
