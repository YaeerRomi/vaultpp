#include "itemmanager.h"
#include "encryptionmanager.h"
#include "databasemanager.h"
#include "usermanager.h"
#include "user.h"

#include <QDebug>
#include <algorithm>


ItemManager::ItemManager(User& cur, DatabaseManager* db, EncryptionManager* enc, UserManager* user_manager)
    : cur_(cur), db_(db), enc_(enc), user_(user_manager)
{}

// CRUD Methods
int ItemManager::addItem(const Item& item) {
    if (item.getTitle().empty()) {
        qWarning() << "ItemManager::addItem: title empty";
        return -1;
    }


    // Create Persist copy and encrypt password
    Item persist_item = item;
    if (!enc_) {
        qWarning() << "ItemManager::addItem: no EncryptionManager";
        return -1;
    }

    std::string user_key = cur_.getKey();
    if (user_key.empty()) {
        qWarning() << "ItemManager::addItem: user key missing";
        return -1;
    }
    std::string encrypted = enc_->encryptPasswordEntry(persist_item.getPassword(), user_key);
    persist_item.setPassword(encrypted);


    if (!db_) {
        qWarning() << "ItemManager::addItem: no DatabaseManager";
        return -1;
    }

    int created_id = db_->insertItem(cur_, persist_item);
    if (created_id <= 0) {
        qWarning() << "ItemManager::addItem: DB insert failed";
        return -1;
    }

    Item in_memory_item = item;
    in_memory_item.setId(created_id);

    if (!user_) {
        qWarning() << "ItemManager::addItem: no ItemManager";
        return -1;
    }

    user_->addItemToUser(in_memory_item);
    return created_id;
}
bool ItemManager::deleteItem(const Item& item){
    int id = item.getId();
    if (id <= 0) return false;

    if (!db_->deleteItemById(cur_, id, item)) {
        qWarning() << "ItemManager::deleteItemById: DB delete failed";
        return false;
    }

    user_->removeItemInUser(item);
    return true;
}

bool ItemManager::updateItem(const Item& item) {
    int id = item.getId();
    if (id <= 0) return false;


    Item persist_item = item;
    std::string user_key = cur_.getKey();
    if (user_key.empty()) {
        qWarning() << "ItemManager::updateItem: user key missing";
        return false;
    }
    persist_item.setPassword(enc_->encryptPasswordEntry(persist_item.getPassword(), user_key));

    if (!db_->updateItemById(id, persist_item)) {
        qWarning() << "ItemManager::updateItem: DB update failed";
        return false;
    }

    user_->updateItemInUser(item);
    return true;
}

bool ItemManager::loadItems()
{
    if (!db_) {
        qWarning() << "ItemManager::loadItems: no DatabaseManager";
        return false;
    }

    // Pull encrypted items from DB
    std::vector<Item> enc_items = db_->getItemsForUser(cur_);
    std::vector<Item> dec_items;
    dec_items.reserve(enc_items.size());

    std::string user_key = cur_.getKey();
    if (user_key.empty()) {
        qWarning() << "ItemManager::loadItems: user key is empty – cannot decrypt items";
        // Option A: still load encrypted items into memory
        // for (auto &e : encItems) decItems.push_back(e);
        // cur_.setItems(decItems);
        return false;
    }

    for (auto &e : enc_items) {
        Item d = e;

        const std::string &cipher = e.getPassword();

        // If there's no stored password, just pass the item through
        if (cipher.empty()) {
            dec_items.push_back(std::move(d));
            continue;
        }

        if (!enc_) {
            qWarning() << "ItemManager::loadItems: no EncryptionManager – keeping ciphertext in memory";
            dec_items.push_back(std::move(d));
            continue;
        }

        try {
            std::string plain = enc_->decryptPasswordEntry(cipher, user_key);
            d.setPassword(plain);
            dec_items.push_back(std::move(d));
        } catch (const std::exception &ex) {
            qWarning() << "ItemManager::loadItems: failed to decrypt item id"
                       << e.getId() << ":" << ex.what();
            // Option A (safer): skip the bad item entirely
            // continue;

            // Option B (debug-friendlier): keep it but mark the password as failed
            d.setPassword("<decryption failed>");
            dec_items.push_back(std::move(d));
        }
    }

    cur_.setItems(dec_items);
    return true;
}
