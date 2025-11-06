#include "itemmanager.h"
#include "encryptionmanager.h"
#include "databasemanager.h"
#include "usermanager.h"
#include "user.h"


ItemManager::ItemManager(User& cur, DatabaseManager* db, EncryptionManager* enc, UserManager* uMgr)
    : cur_(cur), db_(db), enc_(enc), uMgr_(uMgr)
{}

// CRUD Methods
bool ItemManager::addItem(const Item& item) {
    Item itemToAdd = item;
    Item itemToPersist = itemToAdd;

    std::string encrypted_pass;

    if (item.getTitle().empty()) {
        return false;
    }

    encrypted_pass = enc_->encryptPasswordEntry(itemToPersist.getPassword(), "123");
    itemToPersist.setPassword(encrypted_pass);

    if (db_->insertItem(cur_, itemToPersist)){
        return uMgr_->addItemtoList(itemToAdd);; // Persisnt
    }

    return false;
}
bool ItemManager::deleteItem(const Item& item){return false;}

bool ItemManager::editItem(const Item& prevItem, const Item& editedItem) {

}

bool ItemManager::loadItems(){
    std::vector<Item> items = db_->getItemsForUser(cur_);
    if (items.empty()) {
        return false;
    }

    cur_.setItems(items);
    return true;
}
