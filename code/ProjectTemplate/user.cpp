/**
 * user.cpp
 * Implementation of the User class.
 * Mostly standard getters and setters.
 */

#include "user.h"
#include <utility>

User::User(std::string username, std::string master_hash, std::string salt)
    : username_(std::move(username)),
      master_hash_(std::move(master_hash)),
      kdf_salt_(std::move(salt))
{}

// Standard Accessors
const std::string& User::getUsername() const { return username_; }
const std::string& User::getMasterHash() const { return master_hash_; }
const std::string& User::getKdfSalt() const {return kdf_salt_;}
const std::string& User::getKey() const { return key_; }
const std::vector<Item>& User::getItems() const { return items_; }
int User::getLockoutSeconds() const {return lockout_seconds_; }

// Standard Mutators
void User::setUsername(const std::string &username) { username_ = username; }
void User::setMasterHash(const std::string &hash) { master_hash_ = hash; }
void User::setKdfSalt(const std::string &salt) {kdf_salt_ = salt; }
void User::setKey(const std::string &key) { key_ = key; }
void User::setItems(const std::vector<Item> &items) { items_ = items; }
void User::setLockoutSeconds(int seconds) { lockout_seconds_ = seconds; }
