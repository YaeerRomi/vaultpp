#include "itemmanager.h"
#include "encryptionmanager.h"
#include "databasemanager.h"
#include "usermanager.h"
#include "user.h"

#include <QDebug>


ItemManager::ItemManager(User& cur, DatabaseManager* db, EncryptionManager* enc, UserManager* uMgr)
    : cur_(cur), db_(db), enc_(enc), uMgr_(uMgr)
{}

// CRUD Methods
int ItemManager::addItem(const Item& item) {
    if (item.getTitle().empty()) {
        qWarning() << "ItemManager::addItem: title empty";
        return -1;
    }


    // Create Persist copy and encrypt password
    Item persistItem = item;
    if (!enc_) {
        qWarning() << "ItemManager::addItem: no EncryptionManager";
        return -1;
    }

    std::string userKey = cur_.getKey();
    if (userKey.empty()) {
        qWarning() << "ItemManager::addItem: user key missing";
        return -1;
    }
    std::string encrypted = enc_->encryptPasswordEntry(persistItem.getPassword(), userKey);
    persistItem.setPassword(encrypted);


    if (!db_) {
        qWarning() << "ItemManager::addItem: no DatabaseManager";
        return -1;
    }

    int createdId = db_->insertItem(cur_, persistItem);
    if (createdId <= 0) {
        qWarning() << "ItemManager::addItem: DB insert failed";
        return -1;
    }

    Item inMemoryItem = item;
    inMemoryItem.setId(createdId);

    if (!uMgr_) {
        qWarning() << "ItemManager::addItem: no ItemManager";
        return -1;
    }

    uMgr_->addItemToUser(inMemoryItem);
    return createdId;
}
bool ItemManager::deleteItem(const Item& item){
    int id = item.getId();
    if (id <= 0) return false;

    if (!db_->deleteItemById(cur_, id, item)) {
        qWarning() << "ItemManager::deleteItemById: DB delete failed";
        return false;
    }

    uMgr_->removeItemInUser(item);
    return true;
}

bool ItemManager::updateItem(const Item& item) {
    int id = item.getId();
    if (id <= 0) return false;


    Item persistItem = item;
    std::string userKey = cur_.getKey();
    if (userKey.empty()) {
        qWarning() << "ItemManager::updateItem: user key missing";
        return false;
    }
    persistItem.setPassword(enc_->encryptPasswordEntry(persistItem.getPassword(), userKey));

    if (!db_->updateItemById(id, persistItem)) {
        qWarning() << "ItemManager::updateItem: DB update failed";
        return false;
    }

    uMgr_->updateItemInUser(item);
    return true;
}

bool ItemManager::loadItems()
{
    if (!db_) {
        qWarning() << "ItemManager::loadItems: no DatabaseManager";
        return false;
    }

    // Pull encrypted items from DB
    std::vector<Item> encItems = db_->getItemsForUser(cur_);
    std::vector<Item> decItems;
    decItems.reserve(encItems.size());

    std::string userKey = cur_.getKey();
    if (userKey.empty()) {
        qWarning() << "ItemManager::loadItems: user key is empty – cannot decrypt items";
        // Option A: still load encrypted items into memory
        // for (auto &e : encItems) decItems.push_back(e);
        // cur_.setItems(decItems);
        return false;
    }

    for (auto &e : encItems) {
        Item d = e;

        const std::string &cipher = e.getPassword();

        // If there's no stored password, just pass the item through
        if (cipher.empty()) {
            decItems.push_back(std::move(d));
            continue;
        }

        if (!enc_) {
            qWarning() << "ItemManager::loadItems: no EncryptionManager – keeping ciphertext in memory";
            decItems.push_back(std::move(d));
            continue;
        }

        try {
            std::string plain = enc_->decryptPasswordEntry(cipher, userKey);
            d.setPassword(plain);
            decItems.push_back(std::move(d));
        } catch (const std::exception &ex) {
            qWarning() << "ItemManager::loadItems: failed to decrypt item id"
                       << e.getId() << ":" << ex.what();
            // Option A (safer): skip the bad item entirely
            // continue;

            // Option B (debug-friendlier): keep it but mark the password as failed
            d.setPassword("<decryption failed>");
            decItems.push_back(std::move(d));
        }
    }

    cur_.setItems(decItems);
    return true;
}
