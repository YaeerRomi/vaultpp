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
                         UserManager* userMgr)
    : ctx_(ctx),
      db_(db),
      enc_(enc),
      auth_(auth),
      userMgr_(userMgr)
{ }

AuthenticationManager::LoginResult VaultController::login(const std::string& username, const std::string& password)
{
    AuthenticationManager::LoginResult result;
    if (!auth_ || !userMgr_) {
        result.message = "Internal error: missing services.";
        return result;
    }

    result = auth_->isValidLogin(username, password);
    if (!result.success) return result;

    User lookup;
    lookup.setUsername(username);
    if (!userMgr_->LoadUser(lookup)) {
        result.success = false;
        result.message = "Failed to load user.";
        return result;
    }

    refreshWorkingUserFromContext();
    if (!workingUser_) {
        result.success = false;
        result.message = "Failed to set working user.";
        return result;
    }

    ensureItemManager();
    if (itemMgr_ && !itemMgr_->loadItems()) {
        qWarning() << "VaultController::login: failed to load items for user" << QString::fromStdString(username);
    }

    syncContextFromWorkingUser();
    result.success = true;
    return result;
}

bool VaultController::signup(const std::string& username, const std::string& password)
{
    if (!userMgr_) return false;
    bool ok = userMgr_->CreateUser(username, password);
    refreshWorkingUserFromContext();
    return ok;
}

bool VaultController::changeMasterPassword(const std::string &currentPw, const std::string &newPw)
{
    if (!ctx_ || !userMgr_) {
        return false;
    }

    auto opt = ctx_->getCurrentUser();
    if (!opt.has_value()) {
        return false;
    }

    User user = *opt;

    bool ok = userMgr_->changeMasterPassword(currentPw, newPw);
    if (!ok) {
        return false;
    }

    refreshWorkingUserFromContext();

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

    auto maybeUser = ctx_->getCurrentUser();
    if (!maybeUser.has_value()) {
        qWarning() << "No current user in ApplicationContext.";
        return false;
    }

    User user = maybeUser.value();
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
    if (!itemMgr_) return -1;

    int createdId = itemMgr_->addItem(item);
    if (createdId > 0) refreshWorkingUserFromContext();
    return createdId;
}

bool VaultController::updateItem(const Item& item)
{
    ensureItemManager();
    if (!itemMgr_) return false;

    bool ok = itemMgr_->updateItem(item);
    if (ok) refreshWorkingUserFromContext();
    return ok;
}

bool VaultController::deleteItem(const Item& item)
{
    ensureItemManager();
    if (!itemMgr_) return false;

    bool ok = itemMgr_->deleteItem(item);
    if (ok) refreshWorkingUserFromContext();
    return ok;
}

bool VaultController::reloadItems()
{
    ensureItemManager();
    if (!itemMgr_) return false;

    bool ok = itemMgr_->loadItems();
    if (ok) syncContextFromWorkingUser();
    return ok;
}

std::optional<User> VaultController::currentUser() const
{
    if (workingUser_) return workingUser_;
    if (!ctx_) return std::nullopt;
    return ctx_->getCurrentUser();
}

void VaultController::logout()
{
    itemMgr_.reset();
    workingUser_.reset();
    if (ctx_) {
        ctx_->clearCurrentUser();
    }
}

void VaultController::setWorkingUser(const User& user)
{
    if (!workingUser_) workingUser_.emplace(user);
    else *workingUser_ = user;
    ensureItemManager();
}

void VaultController::ensureItemManager()
{
    if (!workingUser_) {
        refreshWorkingUserFromContext();
        if (!workingUser_) return;
    }
    if (!itemMgr_) {
        itemMgr_ = std::make_unique<ItemManager>(*workingUser_, db_, enc_, userMgr_);
    }
}

void VaultController::syncContextFromWorkingUser()
{
    if (ctx_ && workingUser_) ctx_->setCurrentUser(*workingUser_);
}

void VaultController::refreshWorkingUserFromContext()
{
    if (!ctx_) return;
    auto opt = ctx_->getCurrentUser();
    if (!opt.has_value()) return;
    setWorkingUser(opt.value());
}
