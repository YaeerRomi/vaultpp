/**
 * vaultcontroller.cpp
 * Implementation of the vault controller class.
 * Ctritical logic: Facilitates ui -> code
 *  Login users
 *  Signup users
 *  Change master password
 *  CRUD for vault items
 *  set current active users
 *
 * Rest is mostly to ensrue managers are up and running
 */


#include "vaultcontroller.h"

#include "applicationcontext.h"
#include "databasemanager.h"
#include "encryptionmanager.h"
#include "authenticationmanager.h"
#include "usermanager.h"
#include "itemmanager.h"
#include "user.h"
#include "item.h"

#include <QDebug>

VaultController::VaultController(ApplicationContext* ctx,
                         DatabaseManager* db,
                         EncryptionManager* enc,
                         AuthenticationManager* auth,
                         UserManager* user_manager)
    : ctx_(ctx),
      db_(db),
      enc_(enc),
      auth_(auth),
      user_(user_manager)
{ }

AuthenticationManager::LoginResult VaultController::login(const std::string& username, const std::string& password)
{
    AuthenticationManager::LoginResult result;
    if (!auth_ || !user_) {
        result.message = "Internal error: missing services.";
        return result;
    }

    // 1. Verify credentials via Auth Manager
    result = auth_->isValidLogin(username, password);
    if (!result.success) return result;

    // 2. Load the full user object (with salt, hash, etc.)
    User lookup_user;
    lookup_user.setUsername(username);
    if (!user_->LoadUser(lookup_user)) {
        result.success = false;
        result.message = "Failed to load user.";
        return result;
    }

    // 3. Initialize the session state
    refreshWorkingUserFromContext();
    if (!working_user_) {
        result.success = false;
        result.message = "Failed to set working user.";
        return result;
    }

    // 4. Load the user's vault items immediately upon login
    ensureItemManager();
    if (item_mgr_ && !item_mgr_->loadItems()) {
        qWarning() << "VaultController::login: failed to load items for user" << QString::fromStdString(username);
    }

    syncContextFromWorkingUser();
    result.success = true;
    return result;
}

bool VaultController::signup(const std::string& username, const std::string& password)
{
    if (!user_) return false;
    bool ok = user_->CreateUser(username, password);
    refreshWorkingUserFromContext();
    return ok;
}

bool VaultController::changeMasterPassword(const std::string &current_pw, const std::string &new_pw)
{
    if (!ctx_ || !user_) {
        return false;
    }

    auto opt = ctx_->getCurrentUser();
    if (!opt.has_value()) {
        return false;
    }

    User user = *opt;

    // 1. Update the user's master password (hash and salt) in the DB
    bool ok = user_->changeMasterPassword(current_pw, new_pw);
    if (!ok) {
        return false;
    }

    // 2. Refresh local user state with the NEW encryption key
    refreshWorkingUserFromContext();

    // 3. CRITICAL: Re-encrypt every item with the new key.
    // Since the master password changed, the derived key changed.
    // The ItemManager (inside updateItem) handles the re-encryption logic
    // using the new key currently in the session.
    for (auto &it : user.getItems()) {
        updateItem(it);
    }

    // Refresh working user so everything stays consistent
    return true;
}

bool VaultController::changeCurrentUserLockoutSeconds(int seconds)
{
    if (seconds <= 0) {
        return false;
    }

    auto maybe_user = ctx_->getCurrentUser();
    if (!maybe_user.has_value()) {
        qWarning() << "No current user in ApplicationContext.";
        return false;
    }

    User user = maybe_user.value();
    user.setLockoutSeconds(seconds);

    // Persist to DB
    if (!db_->updateUser(user)) {
        qWarning() << "Failed to persist lockout seconds for user"
                   << QString::fromStdString(user.getUsername());
        return false;
    }

    // Update ApplicationContext copy
    ctx_->setCurrentUser(user);
    return true;
}

int VaultController::createItem(const Item& item)
{
    ensureItemManager();
    if (!item_mgr_) return -1;

    int created_id = item_mgr_->addItem(item);
    if (created_id > 0) refreshWorkingUserFromContext();
    return created_id;
}

bool VaultController::updateItem(const Item& item)
{
    ensureItemManager();
    if (!item_mgr_) return false;

    bool ok = item_mgr_->updateItem(item);
    if (ok) refreshWorkingUserFromContext();
    return ok;
}

bool VaultController::deleteItem(const Item& item)
{
    ensureItemManager();
    if (!item_mgr_) return false;

    bool ok = item_mgr_->deleteItem(item);
    if (ok) refreshWorkingUserFromContext();
    return ok;
}

bool VaultController::reloadItems()
{
    ensureItemManager();
    if (!item_mgr_) return false;

    bool ok = item_mgr_->loadItems();
    if (ok) syncContextFromWorkingUser();
    return ok;
}

std::optional<User> VaultController::currentUser() const
{
    if (working_user_) return working_user_;
    if (!ctx_) return std::nullopt;
    return ctx_->getCurrentUser();
}

void VaultController::logout()
{
    item_mgr_.reset();
    working_user_.reset();
    if (ctx_) {
        ctx_->clearCurrentUser();
    }
}

void VaultController::setWorkingUser(const User& user)
{
    if (!working_user_) working_user_.emplace(user);
    else *working_user_ = user;
    ensureItemManager();
}

void VaultController::ensureItemManager()
{
    if (!working_user_) {
        refreshWorkingUserFromContext();
        if (!working_user_) return;
    }
    if (!item_mgr_) {
        item_mgr_ = std::make_unique<ItemManager>(*working_user_, db_, enc_, user_);
    }
}

void VaultController::syncContextFromWorkingUser()
{
    if (ctx_ && working_user_) ctx_->setCurrentUser(*working_user_);
}

void VaultController::refreshWorkingUserFromContext()
{
    if (!ctx_) return;
    auto opt = ctx_->getCurrentUser();
    if (!opt.has_value()) return;
    setWorkingUser(opt.value());
}
