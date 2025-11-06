#ifndef ITEMMANAGER_H
#define ITEMMANAGER_H

#include "user.h"

class ItemManager
{
private:
    User currentUser;

public:
    ItemManager(User& currentUser);

    // CRUD Methods
    bool addItem() {}
};

#endif // ITEMMANAGER_H
