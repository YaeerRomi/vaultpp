#include "userfactory.h"

#include "encryptionmanager.h"

UserFactory::UserFactory(EncryptionManager& enc)
    : enc_(enc)
{}

User UserFactory::createNewUser(const std::string& username,
                                const std::string& master_password) const
{
    User user;
    user.setUsername(username);

    std::string master_hash = enc_.hashMasterPassword(master_password);
    user.setMasterHash(master_hash);

    std::string salt = enc_.generateKdfSalt();
    user.setKdfSalt(salt);

    user.setKey(enc_.deriveKeyFromMasterPasswordB64(master_hash, salt));
    return user;
}

User UserFactory::hydrateFromDatabaseRecord(const User& persisted_user) const
{
    User hydrated = persisted_user;
    const std::string& hash = hydrated.getMasterHash();
    const std::string& salt = hydrated.getKdfSalt();

    if (!hash.empty() && !salt.empty()) {
        hydrated.setKey(enc_.deriveKeyFromMasterPasswordB64(hash, salt));
    }

    return hydrated;
}
