#ifndef ENCRYPTIONMANAGER_H
#define ENCRYPTIONMANAGER_H

#include <string>
#include <vector>


/**
 * @brief The EncryptionManager class is a wrapper around libsodium.
 *
 * Responsibilities:
 * - Hashing master passwords securely using Argon2.
 * - Generating Cryptographically Secure Random salts.
 * - Deriving encryption keys from passwords.
 * - Encrypting/Decrypting vault data using Authenticated Encryption (AEAD).
 *
 * This class is implemented as a Singleton to ensure libsodium is initialized once.
 */
class EncryptionManager
{
protected:
    EncryptionManager();

private:

    // Helper functions for Base64 encoding/decoding
    static std::string toB64(const unsigned char* data, size_t n);
    static std::vector<unsigned char> fromB64(const std::string& b64);

public:

    /**
     * @brief Access the singleton instance. Initializes libsodium on first call.
     */
    static EncryptionManager& getInstance();
    virtual ~EncryptionManager() = default;

    /**
     * @brief Hashes the master password for storage verification (Argon2).
     * @return The hashed password string.
     */
    virtual std::string hashMasterPassword(const std::string& plain_text);

    /**
     * @brief Verifies a plaintext password against a stored Argon2 hash.
     */
    virtual bool verifyMasterPassword(const std::string& stored_hash, const std::string& attempt);

    /**
     * @brief Derives a symmetric encryption key from the master password + salt.
     * This key is used for encrypting/decrypting the actual vault items.
     */
    virtual std::string deriveKeyFromMasterPasswordB64(const std::string& password, const std::string& kdf_salt_b64);

    /**
     * @brief Generates a random salt for Key Derivation (KDF).
     */
    virtual std::string generateKdfSalt();

    /**
     * @brief Encrypts data using XChaCha20-Poly1305.
     * @param plaintext The raw data to encrypt.
     * @param key_b64 The derived session key.
     * @return Base64 string containing both the Nonce and the Ciphertext.
     */
    virtual std::string encryptPasswordEntry(const std::string& plaintext, const std::string& key_b64);

    /**
     * @brief Decrypts data using XChaCha20-Poly1305.
     * @param blob_b64 Base64 string containing Nonce + Ciphertext.
     */
    virtual std::string decryptPasswordEntry(const std::string& blob_b64, const std::string& key_b64);

    // Disable copy/move to enforce Singleton pattern
    EncryptionManager(const EncryptionManager&) = delete;
    EncryptionManager& operator=(const EncryptionManager&) = delete;
    EncryptionManager(EncryptionManager&&) = delete;
    EncryptionManager& operator=(EncryptionManager&&) = delete;
};

#endif // ENCRYPTIONMANAGER_H
