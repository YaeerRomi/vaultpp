#ifndef ITEMMANAGER_H
#define ITEMMANAGER_H

#include "user.h"
#include "applicationcontext.h"

class ItemManager
{
private:
    User currentUser;

public:
    explicit ItemManager(ApplicationContext& ctx);

    // CRUD Methods
    bool addItem();
    bool deleteItem();
    bool editItem();
};

#endif // ITEMMANAGER_H
