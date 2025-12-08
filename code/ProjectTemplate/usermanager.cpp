#include "usermanager.h"

#include "databasemanager.h"
#include "encryptionmanager.h"
#include "applicationcontext.h"
#include "userfactory.h"

#include <algorithm>
#include <vector>

// constructor
UserManager::UserManager(ApplicationContext& ctx, DatabaseManager* db, EncryptionManager* enc)
    : db_(db), enc_(enc), ctx_(ctx)
{ }

/*
 * LoadUser:
 * - Interpret `user.getUsername()` as the key
 * - Pull the user record from DB and set it into ApplicationContext
 * - Return true on success, false otherwise
 */
bool UserManager::LoadUser(const User &user) {
    if (!db_ || !enc_) return false;

    // fetch from DB by username
    auto opt_user = db_->getUser(user.getUsername());
    if (!opt_user.has_value()) return false;

    UserFactory factory(*enc_);
    User hydrated = factory.hydrateFromDatabaseRecord(*opt_user);

    // set the fully-populated user into application context
    ctx_.setCurrentUser(std::move(hydrated));
    return true;
}

/*
 * CreateUser:
 * - Check duplicate
 * - Derive masterHash via EncryptionManager
 * - Insert into DB
 * - Verify insert by re-reading DB and only then set current user
 */
bool UserManager::CreateUser(const std::string &username, const std::string &master_password) {
    if (!db_ || !enc_) return false;

    // (1) check duplicate
    if (db_->getUser(username).has_value()) return false;

    UserFactory factory(*enc_);
    User new_user = factory.createNewUser(username, master_password);

    // Note: DatabaseManager::insertUser currently returns void in your header.
    // We call it and then verify via getUser. If you later change insertUser to return bool,
    // you can check that directly instead of re-querying.
    db_->insertUser(new_user);

    // verify insert succeeded by reloading from DB
    auto opt_user = db_->getUser(username);
    if (!opt_user.has_value()) {
        // insertion didn't persist (or DB error)
        return false;
    }

    User hydrated = factory.hydrateFromDatabaseRecord(*opt_user);

    // set current user to the DB record
    ctx_.setCurrentUser(std::move(hydrated));
    return true;
}


void UserManager::addItemToUser(const Item &item) {
    auto opt = ctx_.getCurrentUser();
    if (!opt) return;

    User user = *opt;
    std::vector<Item> items = user.getItems();
    auto cmp = [](const Item &a, const Item &b) {
        return a.getTitle() < b.getTitle();
    };

    auto it = std::lower_bound(items.begin(), items.end(), item, cmp);
    items.insert(it, item);
    user.setItems(items);
    ctx_.setCurrentUser(std::move(user));

}

void UserManager::updateItemInUser(const Item &item) {
    auto opt = ctx_.getCurrentUser();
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
    ctx_.setCurrentUser(std::move(user));
}



void UserManager::removeItemInUser(const Item &item) {
    auto opt = ctx_.getCurrentUser();
    if (!opt) return;

    User user = *opt;
    std::vector<Item> items = user.getItems();

    items.erase(std::remove_if(items.begin(), items.end(), [=](const Item& it){return it.getId() == item.getId();}), items.end());

    user.setItems(items);
    ctx_.setCurrentUser(std::move(user));
}

bool UserManager::changeMasterPassword(
    const std::string &master_password,
    const std::string &new_master_password)
{
    if (!db_ || !enc_) return false;

    auto opt_user = ctx_.getCurrentUser();
    if (!opt_user.has_value()) {
        qWarning() << "changeMasterPassword: user not found";
        return false;
    }

    User user = *opt_user;
    const std::string old_hash = user.getMasterHash();

    // 2. Verify current master password
    if (!enc_->verifyMasterPassword(old_hash, master_password)) {
        qWarning() << "changeMasterPassword: current password invalid";
        return false;
    }

    // 6. Hash the NEW master password
    std::string new_master_hash = enc_->hashMasterPassword(new_master_password);
    user.setMasterHash(new_master_hash);

    std::string new_kdf_salt = enc_->generateKdfSalt();
    user.setKdfSalt(new_kdf_salt);

    // 7. Derive NEW key from newHash + (possibly new) kdfSalt
    std::string new_key = enc_->deriveKeyFromMasterPasswordB64(new_master_hash, new_kdf_salt);
    user.setKey(new_key);

    // 9. Update the user row in the DB
    if (!db_->updateUser(user)) {
        qWarning() << "changeMasterPassword: failed to update user master hash";
        return false;
    }

    ctx_.setCurrentUser(user);
    return true;
}

void UserManager::setLockoutSeconds(int seconds){
    ctx_.setLockoutSeconds(seconds);
}

bool UserManager::addItemtoList(Item &new_item) {
    // get const-ref to optional
    const auto &opt_user = ctx_.getCurrentUser();
    if (!opt_user) return false; // no current user

    // copy user so we can mutate it
    User user = *opt_user; // copy of stored user

    // Persist item first if DB is available
    if (db_) {
        int created_id = db_->insertItem(user, new_item);
        if (created_id == 0) return false;
        new_item.setId(created_id); // set id on item
    }

    // Insert into user's item list in case-sensitive ASCII order
    std::vector<Item> items = user.getItems();

    auto cmp = [](const Item &a, const Item &b) {
        return a.getTitle() < b.getTitle();
    };

    auto it = std::lower_bound(items.begin(), items.end(), new_item, cmp);
    items.insert(it, new_item);

    // write back into application context
    user.setItems(items);
    ctx_.setCurrentUser(std::move(user));

    return true;
}
