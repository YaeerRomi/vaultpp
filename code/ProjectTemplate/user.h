#ifndef USER_H
#define USER_H

#include "item.h"
#include <string>
#include <vector>


/**
 * @brief The User class represents a single user in the system.
 *
 * It holds the user's credentials (hashed), encryption metadata (salt),
 * and the list of password items they own. It acts as a Data Transfer Object (DTO)
 * between the database and the application logic.
 */
class User {
public:
    User() = default;

    /**
     * @brief Constructs a user with specific security credentials.
     * @param username The unique login name.
     * @param master_hash The hashed master password for authentication verify.
     * @param salt The unique salt used for Key Derivation (KDF).
     */
    User(std::string username, std::string master_hash, std::string salt);

    // --- Getters ---
    const std::string& getUsername() const;

    /**
     * @brief Returns the hash of the master password.
     * Used for login verification, not for encryption.
     */
    const std::string& getMasterHash() const;

    /**
     * @brief Returns the random salt used to derive the user's encryption key.
     */
    const std::string& getKdfSalt() const;

    /**
     * @brief Returns the derived encryption key (Base64 encoded).
     * Note: This is sensitive data and should be cleared from memory when not in use.
     */
    const std::string& getKey() const;
    const std::vector<Item>& getItems() const;

    /**
     * @brief Gets the duration (in seconds) the app should remain unlocked.
     */
    int getLockoutSeconds() const;

    // --- Setters ---
    void setUsername(const std::string& username);
    void setMasterHash(const std::string& hash);
    void setKdfSalt(const std::string& salt);
    void setKey(const std::string& key);
    void setItems(const std::vector<Item>& items);
    void setLockoutSeconds(int seconds);

private:
    std::string username_;
    std::string master_hash_;   // Stored hash for login validation
    std::string kdf_salt_;      // Salt for deriving encryption key
    std::string key_;           // The actual derived key (kept in memory only)
    std::vector<Item> items_;   // List of vault items belonging to this user
    int lockout_seconds_{60};   // Default auto-lock timer
};


#endif // USER_H
