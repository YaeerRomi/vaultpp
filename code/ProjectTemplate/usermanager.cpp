/**
 * usermanager.cpp
 * Implementation of the user manager class.
 * Ctritical logic: Manages all user behaviour
 *  LoadsUser from db
 *  Creates new user
 *  Adds item to user in memory
 *  updates user items in memory
 *  removes user items in memory
 *  changes uesr master passoword
 *  change user defined settings: lockout seconds
 *
 */

#include "usermanager.h"

#include "databasemanager.h"
#include "encryptionmanager.h"
#include "applicationcontext.h"
#include "userfactory.h"

#include <algorithm>
#include <vector>


UserManager::UserManager(ApplicationContext& ctx, DatabaseManager* db, EncryptionManager* enc)
    : db_(db), enc_(enc), ctx_(ctx)
{ }

bool UserManager::LoadUser(const User &user) {
    if (!db_ || !enc_) return false;

    // 1. Fetch the raw user record from the database using the username
    auto opt_user = db_->getUser(user.getUsername());
    if (!opt_user.has_value()) return false;

    // 2. Use the Factory to "hydrate" the user
    // This step is crucial because it re-derives the in-memory encryption key
    // using the stored hash and salt.
    UserFactory factory(*enc_);
    User hydrated = factory.hydrateFromDatabaseRecord(*opt_user);

    // 3. Set the fully-populated user (with key) into the application context
    ctx_.setCurrentUser(std::move(hydrated));
    return true;
}

bool UserManager::CreateUser(const std::string &username, const std::string &master_password) {
    if (!db_ || !enc_) return false;

    // 1. Check for duplicates before expensive crypto operations
    if (db_->getUser(username).has_value()) return false;

    // 2. Create the user object with all security fields (Hash, Salt, Key)
    UserFactory factory(*enc_);
    User new_user = factory.createNewUser(username, master_password);

    // 3. Persist to Database
    db_->insertUser(new_user);

    // 4. Verify insert succeeded by reloading from DB
    // This ensures what is in memory matches exactly what is on disk.
    auto opt_user = db_->getUser(username);
    if (!opt_user.has_value()) {
        // insertion didn't persist (or DB error)
        return false;
    }

    User hydrated = factory.hydrateFromDatabaseRecord(*opt_user);

    // 5. Log the user in immediately (set context)
    ctx_.setCurrentUser(std::move(hydrated));
    return true;
}


void UserManager::addItemToUser(const Item &item) {
    auto opt = ctx_.getCurrentUser();
    if (!opt) return;

    User user = *opt;
    std::vector<Item> items = user.getItems();

    // Insert item while maintaining sort order (by Title)
    auto cmp = [](const Item &a, const Item &b) {
        return a.getTitle() < b.getTitle();
    };

    auto it = std::lower_bound(items.begin(), items.end(), item, cmp);
    items.insert(it, item);

    // Update context
    user.setItems(items);
    ctx_.setCurrentUser(std::move(user));

}

void UserManager::updateItemInUser(const Item &item) {
    auto opt = ctx_.getCurrentUser();
    if (!opt) return;

    User user = *opt;
    std::vector<Item> items = user.getItems();

    // Find item by ID and replace it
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

    // Erase-remove idiom to delete item by ID
    items.erase(std::remove_if(items.begin(), items.end(),
            [=](const Item& it){return it.getId() == item.getId();}),
            items.end());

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

    // 1. Security Check: Must verify the OLD password before allowing change
    if (!enc_->verifyMasterPassword(old_hash, master_password)) {
        qWarning() << "changeMasterPassword: current password invalid";
        return false;
    }

    // 2. Generate NEW security credentials
    std::string new_master_hash = enc_->hashMasterPassword(new_master_password);
    user.setMasterHash(new_master_hash);

    // Generate a fresh salt for the new password
    std::string new_kdf_salt = enc_->generateKdfSalt();
    user.setKdfSalt(new_kdf_salt);

    // 3. Derive the NEW encryption key
    // Note: The system uses the master_hash as the seed for the KDF
    std::string new_key = enc_->deriveKeyFromMasterPasswordB64(new_master_hash, new_kdf_salt);
    user.setKey(new_key);

    // 4. Update the user row in the DB
    if (!db_->updateUser(user)) {
        qWarning() << "changeMasterPassword: failed to update user master hash";
        return false;
    }

    // Update context with the new user state (containing the new key)
    ctx_.setCurrentUser(user);
    return true;
}

void UserManager::setLockoutSeconds(int seconds){
    ctx_.setLockoutSeconds(seconds);
}

bool UserManager::addItemtoList(Item &new_item) {
    const auto &opt_user = ctx_.getCurrentUser();
    if (!opt_user) return false; // no current user

    User user = *opt_user;

    // 1. Persist to DB first to generate the ID
    if (db_) {
        int created_id = db_->insertItem(user, new_item);
        if (created_id == 0) return false;
        new_item.setId(created_id); // set id on item
    }

    // 2. Insert into local sorted list
    std::vector<Item> items = user.getItems();

    auto cmp = [](const Item &a, const Item &b) {
        return a.getTitle() < b.getTitle();
    };

    auto it = std::lower_bound(items.begin(), items.end(), new_item, cmp);
    items.insert(it, new_item);

    // 3. Update Context
    user.setItems(items);
    ctx_.setCurrentUser(std::move(user));

    return true;
}
