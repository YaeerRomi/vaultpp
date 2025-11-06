#include "itemmanager.h"
#include "encryptionmanager.h"
// #include "usermanager.h"
#include "user.h"


ItemManager::ItemManager(ApplicationContext& ctx)
    : ctx_(ctx)
{}

// CRUD Methods
bool ItemManager::addItem(const Item& item) {
    Item itemToAdd = item;

    EncryptionManager enc;
    std::string encrypted_pass;

    if (item.getTitle().empty()) {
        return false;
    }
    // Let gui know

    const User& user = ctx_.getCurrentUser();
    // user.getKey
    // user.addItem // Should addItem be user manager or user? // Add to item list

    encrypted_pass = enc.encryptPasswordEntry(itemToAdd.getPassword(), "123");
    itemToAdd.setPassword(encrypted_pass);
    // insertItem(Item) // Persisnt

}
bool ItemManager::deleteItem(const Item& item);

bool ItemManager::editItem(const Item& prevItem, const Item& editedItem) {

}

bool ItemManager::loadItems();
