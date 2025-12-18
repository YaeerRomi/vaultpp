#ifndef USERFACTORY_H
#define USERFACTORY_H

#include <string>
#include "user.h"

class EncryptionManager;

/**
 * @brief The UserFactory class is responsible for creating User instances.
 *
 * It handles the generation of security credentials (hashing, salting)
 * when creating new users, and the reconstruction of sensitive keys
 * when loading existing users from the database.
 */
class UserFactory {
public:
    explicit UserFactory(EncryptionManager& enc);

    /**
     * @brief Creates a brand new user (e.g., during Sign Up).
     *
     * This method will:
     * 1. Hash the provided master password.
     * 2. Generate a random KDF salt.
     * 3. Derive the encryption key.
     *
     * @param username The new username.
     * @param master_password The plaintext master password.
     * @return A fully populated User object ready for persistence.
     */
    User createNewUser(const std::string& username,
                       const std::string& master_password) const;

    /**
     * @brief Reconstructs a User object from a database record.
     *
     * This method takes a user object containing stored data (Hash, Salt)
     * and re-derives the volatile encryption key so the user can be used
     * in the current session.
     *
     * @param persisted_user The user object loaded directly from DB.
     * @return A hydrated User object containing the derived Key.
     */
    User hydrateFromDatabaseRecord(const User& persisted_user) const;

private:
    EncryptionManager& enc_;
};

#endif // USERFACTORY_H
