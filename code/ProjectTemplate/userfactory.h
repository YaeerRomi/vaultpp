#ifndef USERFACTORY_H
#define USERFACTORY_H

#include <string>
#include "user.h"

class EncryptionManager;

class UserFactory {
public:
    explicit UserFactory(EncryptionManager& enc);

    User createNewUser(const std::string& username,
                       const std::string& masterPassword) const;

    User hydrateFromDatabaseRecord(const User& persistedUser) const;

private:
    EncryptionManager& enc_;
};

#endif // USERFACTORY_H
