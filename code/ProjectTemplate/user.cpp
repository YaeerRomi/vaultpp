#include "user.h"

using namespace std;

User::User(std::string username, std::string masterHash, std::string salt)
    : m_username(std::move(username)),
    m_masterHash(std::move(masterHash)),
    m_kdfSalt(std::move(salt))
{}

const std::string& User::getUsername() const { return m_username; }
const std::string& User::getMasterHash() const { return m_masterHash; }
const std::string& User::getKdfSalt() const {return m_kdfSalt;}
const std::string& User::getKey() const { return m_key; }
int User::getAttempts() const { return m_attempts; }
bool User::getLocked() const { return m_locked; }
const std::vector<Item>& User::getItems() const { return m_items; }
int User::getLockoutSeconds() const {return m_lockoutSeconds; }

void User::setUsername(const std::string &u) { m_username = u; }
void User::setMasterHash(const std::string &h) { m_masterHash = h; }
void User::setKdfSalt(const std::string &s) {m_kdfSalt = s; }
void User::setKey(const std::string &k) { m_key = k; }
void User::setAttempts(int a) { m_attempts = a; }
void User::setLocked(bool l) { m_locked = l; }
void User::setItems(const std::vector<Item> &items) { m_items = items; }
void User::setLockoutSeconds(int s) { m_lockoutSeconds = s; }
