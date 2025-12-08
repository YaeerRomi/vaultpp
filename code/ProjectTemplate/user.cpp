#include "user.h"

#include <utility>

using namespace std;

User::User(std::string username, std::string master_hash, std::string salt)
    : username_(std::move(username)),
      master_hash_(std::move(master_hash)),
      kdf_salt_(std::move(salt))
{}

const std::string& User::getUsername() const { return username_; }
const std::string& User::getMasterHash() const { return master_hash_; }
const std::string& User::getKdfSalt() const {return kdf_salt_;}
const std::string& User::getKey() const { return key_; }
//int User::getAttempts() const { return attempts_; }
//bool User::getLocked() const { return locked_; }
const std::vector<Item>& User::getItems() const { return items_; }
int User::getLockoutSeconds() const {return lockout_seconds_; }

void User::setUsername(const std::string &username) { username_ = username; }
void User::setMasterHash(const std::string &hash) { master_hash_ = hash; }
void User::setKdfSalt(const std::string &salt) {kdf_salt_ = salt; }
void User::setKey(const std::string &key) { key_ = key; }
//void User::setAttempts(int attempts) { attempts_ = attempts; }
//void User::setLocked(bool locked) { locked_ = locked; }
void User::setItems(const std::vector<Item> &items) { items_ = items; }
void User::setLockoutSeconds(int seconds) { lockout_seconds_ = seconds; }
