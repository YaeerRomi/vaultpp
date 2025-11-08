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

    std::string hashMasterPassword(const std::string& plainText);

    bool verifyMasterPassword(const std::string& storedHash, const std::string& attempt);

    std::string deriveKeyFromMasterPasswordB64(const std::string& password, const std::string& kdfSaltB64);

    std::string generateKdfSalt();

    std::string encryptPasswordEntry(const std::string& plaintext, const std::string& keyB64);
    std::string decryptPasswordEntry(const std::string& blobB64, const std::string& keyB64);

    EncryptionManager(const EncryptionManager&) = delete;
    EncryptionManager& operator=(const EncryptionManager&) = delete;
    EncryptionManager(EncryptionManager&&) = delete;
    EncryptionManager& operator=(EncryptionManager&&) = delete;
};

#endif // ENCRYPTIONMANAGER_H
