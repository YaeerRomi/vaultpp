#include "usermanager.h"

#include "databasemanager.h"
#include "encryptionmanager.h"
#include "applicationcontext.h"

#include <algorithm>

using namespace std;

// constructor
UserManager::UserManager(DatabaseManager* db, EncryptionManager* enc)
    : m_db(db), m_enc(enc)
{ }

bool UserManager::LoadUser(const User &user) {
    if (!m_db) {
        // DB not set
        return false;
    }

    // If user already exists, do not create
    auto existing = m_db->getUser(user.getUsername());
    if (existing.has_value()) {
        return false;
    }

    setCurrentUser(user.getUsername());
    return m_db->insertUser(user);;
}

/*
bool UserManager::DeleteUser(const std::string &username) {
    if (!m_db) {
        return false;
    }

    // DatabaseManager currently does not expose deleteUser(...) in the header you provided.
    // Recommended: add the following to DatabaseManager.h/.cpp:
    //
    //    bool deleteUser(const std::string &username);
    //
    // then implement it with SQL: DELETE FROM users WHERE login_id = ?
    //
    // Once implemented, you can do:
    //    bool ok = m_db->deleteUser(username);
    //    if (ok && m_currentUser && m_currentUser->getUsername() == username) m_currentUser.reset();
    //    return ok;
    //
    // Until that API exists we cannot delete a user here.
    return false;
}
*/

bool UserManager::CreateUser(const std::string &username, const std::string &masterPassword) {
    if (!m_db || !m_enc) {
        // both DB and EncryptionManager must be wired to create users
        return false;
    }

    // (1) check if user exists via DB. If exists, return false.
    auto existing = m_db->getUser(username);
    if (existing.has_value()) return false;

    // (2) derive the masterHash using EncryptionManager
    // This uses your EncryptionManager::hashMasterPassword(...)
    std::string masterHash = m_enc->hashMasterPassword(masterPassword);

    // (3) construct User and persist via DatabaseManager
    User u(username, masterHash);

    // Persist user. insertUser returns void in your header; we call it and return true.
    // For better error handling change insertUser to return bool and check it here.
    setCurrentUser(u.getUsername());

    return m_db->insertUser(u);;
}

void UserManager::ComputeUserLockout(const std::string &username) {
    // If DB is available: load user, increment attempts, mark locked if threshold reached, persist.
    if (m_db) {
        auto opt = m_db->getUser(username);
        if (!opt.has_value()) return;

        User u = *opt; // copy
        int attempts = u.getAttempts() + 1;
        u.setAttempts(attempts);
        if (attempts >= m_maxAttempts) u.setLocked(true);

        // Persist updated user back to DB.
        // We reuse insertUser and assume it will upsert; if not, add updateUser(...) to DatabaseManager.
        m_db->insertUser(u);
        return;
    }

    // If DB isn't available, update in-memory current user (if it matches).
    if (m_currentUser && m_currentUser->getUsername() == username) {
        int attempts = m_currentUser->getAttempts() + 1;
        m_currentUser->setAttempts(attempts);
        if (attempts >= m_maxAttempts) m_currentUser->setLocked(true);
    }
}

void UserManager::setCurrentUser(const std::string &username) {
    if (!m_db) {
        m_currentUser.reset();
        return;
    }

    auto opt = m_db->getUser(username);
    if (opt.has_value()) {
        m_currentUser = *opt;
    } else {
        m_currentUser.reset();
    }
}

std::optional<User> UserManager::getCurrentUser() const {
    return m_currentUser;
}

void UserManager::setMaxLoginAttempts(int n) {
    m_maxAttempts = n;
}

void UserManager::setLockoutSeconds(int seconds) {
    m_lockoutSeconds = seconds;
}

void UserManager::addItemtoList(Item &newItem){
    // No current user -> nothing to do
    if (!m_currentUser) return;

    // Copy current items because getItems() returns const&
    std::vector<Item> items = m_currentUser->getItems();

    // Find insert position using lower_bound with default (case-sensitive) comparison.
    // Default std::string compare is lexicographical (ASCII), so 'A' < 'a'.
    auto cmp = [](const Item &a, const Item &b) {
        return a.getTitle() < b.getTitle(); // case-sensitive, ASCII ordering
    };

    auto it = std::lower_bound(items.begin(), items.end(), newItem, cmp);
    items.insert(it, newItem);

    // Store sorted list back into the in-memory user
    m_currentUser->setItems(items);

    // Persist the new item via DatabaseManager if available.
    if (m_db) {
        // Your DatabaseManager::insertItem returns bool per header; check if you want to handle failures
        m_db->insertItem(newItem);
    }
}
