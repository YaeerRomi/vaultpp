#ifndef ENCRYPTIONMANAGER_H
#define ENCRYPTIONMANAGER_H

#include <string>
#include <vector>



class EncryptionManager
{
private:
    EncryptionManager();

    static std::string toB64(const unsigned char* data, size_t n);
    static std::vector<unsigned char> fromB64(const std::string& b64);

public:
    static EncryptionManager& getInstance();

    std::string hashMasterPassword(const std::string& plain_text);

    bool verifyMasterPassword(const std::string& stored_hash, const std::string& attempt);

    std::string deriveKeyFromMasterPasswordB64(const std::string& password, const std::string& kdf_salt_b64);

    std::string generateKdfSalt();

    std::string encryptPasswordEntry(const std::string& plaintext, const std::string& key_b64);
    std::string decryptPasswordEntry(const std::string& blob_b64, const std::string& key_b64);

    EncryptionManager(const EncryptionManager&) = delete;
    EncryptionManager& operator=(const EncryptionManager&) = delete;
    EncryptionManager(EncryptionManager&&) = delete;
    EncryptionManager& operator=(EncryptionManager&&) = delete;
};

#endif // ENCRYPTIONMANAGER_H
