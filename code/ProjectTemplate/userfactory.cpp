/**
 * userfactory.cpp
 * Implementation of the user manager class.
 * Uses factory design.
 * Creates users from sign up,
 * and hydrates users from database
 *
 */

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

    // 1. Hash the password for storage
    std::string master_hash = enc_.hashMasterPassword(master_password);
    user.setMasterHash(master_hash);

    // 2. Generate a unique salt
    std::string salt = enc_.generateKdfSalt();
    user.setKdfSalt(salt);

    // 3. Derive the session encryption key
    // Note: This implementation uses the Hash + Salt to derive the key.
    user.setKey(enc_.deriveKeyFromMasterPasswordB64(master_hash, salt));
    return user;
}

User UserFactory::hydrateFromDatabaseRecord(const User& persisted_user) const
{
    User hydrated = persisted_user;
    const std::string& hash = hydrated.getMasterHash();
    const std::string& salt = hydrated.getKdfSalt();

    // Re-derive the encryption key using the stored Hash and Salt.
    // This allows the user to decrypt their vault items during this session.
    if (!hash.empty() && !salt.empty()) {
        hydrated.setKey(enc_.deriveKeyFromMasterPasswordB64(hash, salt));
    }

    return hydrated;
}
