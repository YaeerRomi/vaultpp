#include "userfactory.h"

#include "encryptionmanager.h"

UserFactory::UserFactory(EncryptionManager& enc)
    : enc_(enc)
{}

User UserFactory::createNewUser(const std::string& username,
                                const std::string& masterPassword) const
{
    User user;
    user.setUsername(username);

    std::string masterHash = enc_.hashMasterPassword(masterPassword);
    user.setMasterHash(masterHash);

    std::string salt = enc_.generateKdfSalt();
    user.setKdfSalt(salt);

    user.setKey(enc_.deriveKeyFromMasterPasswordB64(masterHash, salt));
    return user;
}

User UserFactory::hydrateFromDatabaseRecord(const User& persistedUser) const
{
    User hydrated = persistedUser;
    const std::string& hash = hydrated.getMasterHash();
    const std::string& salt = hydrated.getKdfSalt();

    if (!hash.empty() && !salt.empty()) {
        hydrated.setKey(enc_.deriveKeyFromMasterPasswordB64(hash, salt));
    }

    return hydrated;
}
