#ifndef ITEMMANAGER_H
#define ITEMMANAGER_H

#include "item.h"
#include "applicationcontext.h"

class ItemManager {

public:
    explicit ItemManager(ApplicationContext& ctx);

    // CRUD Methods
    bool addItem(const Item& item);
    bool deleteItem(const Item& item);
    bool editItem(const Item& prevItem, const Item& editedItem);
    bool loadItems();

private:
    ApplicationContext& ctx_;
};

#endif // ITEMMANAGER_H
