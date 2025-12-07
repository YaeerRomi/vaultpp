#include "usermanager.h"

#include "databasemanager.h"
#include "encryptionmanager.h"
#include "applicationcontext.h"

#include <algorithm>
#include <iostream>

using namespace std;

// constructor
UserManager::UserManager(ApplicationContext& ctx, DatabaseManager* db, EncryptionManager* enc)
    : m_db(db), m_enc(enc), m_ctx(ctx)
{ }

/*
 * LoadUser:
 * - Interpret `user.getUsername()` as the key
 * - Pull the user record from DB and set it into ApplicationContext
 * - Return true on success, false otherwise
 */
bool UserManager::LoadUser(const User &user) {
    if (!m_db) return false;

    // fetch from DB by username
    auto opt = m_db->getUser(user.getUsername());
    if (!opt.has_value()) return false;
    std::string masterHash = opt->getMasterHash();
    opt->setKey(m_enc->deriveKeyFromMasterPasswordB64(masterHash, opt->getKdfSalt()));

    // set the fully-populated user into application context
    m_ctx.setCurrentUser(*opt);
    return true;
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

/*
 * CreateUser:
 * - Check duplicate
 * - Derive masterHash via EncryptionManager
 * - Insert into DB
 * - Verify insert by re-reading DB and only then set current user
 */
bool UserManager::CreateUser(const std::string &username, const std::string &masterPassword) {
    if (!m_db || !m_enc) return false;

    // (1) check duplicate
    if (m_db->getUser(username).has_value()) return false;

    // (2) derive / hash master password using EncryptionManager
    std::string masterHash = m_enc->hashMasterPassword(masterPassword);

    // (3) construct User and persist
    User u(username, masterHash, m_enc->generateKdfSalt());


    u.setKey(m_enc->deriveKeyFromMasterPasswordB64(masterHash, u.getKdfSalt()));
    std::cout << "Key: "<< u.getKey() << std::endl;

    // Note: DatabaseManager::insertUser currently returns void in your header.
    // We call it and then verify via getUser. If you later change insertUser to return bool,
    // you can check that directly instead of re-querying.
    m_db->insertUser(u);

    // verify insert succeeded by reloading from DB
    auto opt = m_db->getUser(username);
    if (!opt.has_value()) {
        // insertion didn't persist (or DB error)
        return false;
    }

    // set current user to the DB record
    m_ctx.setCurrentUser(*opt);
    return true;
}


/*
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

void UserManager::setMaxLoginAttempts(int n) {
    m_maxAttempts = n;
}

void UserManager::setLockoutSeconds(int seconds) {
    m_lockoutSeconds = seconds;
}
*/

/*
 * addItemtoList:
 * - Safe: copies optional<User> out of ApplicationContext, modifies the copy, then writes it back.
 * - Persists the new item first (safer). If DB insert fails, in-memory user is not modified.
 *
 */


void UserManager::addItemToUser(const Item &item) {
    auto opt = m_ctx.getCurrentUser();
    if (!opt) return;

    User user = *opt;
    std::vector<Item> items = user.getItems();
    auto cmp = [](const Item &a, const Item &b) {
        return a.getTitle() < b.getTitle();
    };

    auto it = std::lower_bound(items.begin(), items.end(), item, cmp);
    items.insert(it, item);
    user.setItems(items);
    m_ctx.setCurrentUser(std::move(user));

}

void UserManager::updateItemInUser(const Item &item) {
    auto opt = m_ctx.getCurrentUser();
    if (!opt) return;

    User user = *opt;
    std::vector<Item> items = user.getItems();
    for (auto &it :items) {
        if (it.getId() == item.getId()) {
            it = item;
            break;
        }
    }

    user.setItems(items);
    m_ctx.setCurrentUser(std::move(user));
}



void UserManager::removeItemInUser(const Item &item) {
    auto opt = m_ctx.getCurrentUser();
    if (!opt) return;

    User user = *opt;
    vector<Item> items = user.getItems();

    items.erase(std::remove_if(items.begin(), items.end(), [=](const Item& it){return it.getId() == item.getId();}), items.end());

    user.setItems(items);
    m_ctx.setCurrentUser(std::move(user));
}

bool UserManager::addItemtoList(Item &newItem) {
    // get const-ref to optional
    const auto &optUser = m_ctx.getCurrentUser();
    if (!optUser) return false; // no current user

    // copy user so we can mutate it
    User user = *optUser; // copy of stored user

    // Persist item first if DB is available
    if (m_db) {
        int createdId = m_db->insertItem(user, newItem);
        if (createdId == 0) return false;
        newItem.setId(createdId); // set id on item
    }

    // Insert into user's item list in case-sensitive ASCII order
    std::vector<Item> items = user.getItems();

    auto cmp = [](const Item &a, const Item &b) {
        return a.getTitle() < b.getTitle();
    };

    auto it = std::lower_bound(items.begin(), items.end(), newItem, cmp);
    items.insert(it, newItem);

    // write back into application context
    user.setItems(items);
    m_ctx.setCurrentUser(std::move(user));

    return true;
}

bool UserManager::changeMasterPassword(
                                       const std::string &currentPlain,
                                       const std::string &newPlain)
{
    if (!m_db || !m_enc) return false;

    //
    auto optUser = m_ctx.getCurrentUser();
    if (!optUser.has_value()) {
        qWarning() << "changeMasterPassword: user not found";
        return false;
    }

    User user = *optUser;
    const std::string oldHash    = user.getMasterHash();

    // 2. Verify current master password
    if (!m_enc->verifyMasterPassword(oldHash, currentPlain)) {
        qWarning() << "changeMasterPassword: current password invalid";
        return false;
    }

    // 6. Hash the NEW master password
    std::string newMasterHash = m_enc->hashMasterPassword(newPlain);
    user.setMasterHash(newMasterHash);

    std::string newKdfSalt = m_enc->generateKdfSalt();
    user.setKdfSalt(newKdfSalt);

    // 7. Derive NEW key from newHash + (possibly new) kdfSalt
    std::string newKey = m_enc->deriveKeyFromMasterPasswordB64(newMasterHash, newKdfSalt);
    user.setKey(newKey);

    // 9. Update the user row in the DB
    if (!m_db->updateUser(user)) {
        qWarning() << "changeMasterPassword: failed to update user master hash";
        return false;
    }

    m_ctx.setCurrentUser(user);
    return true;
}
