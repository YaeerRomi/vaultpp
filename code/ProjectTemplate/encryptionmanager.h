#ifndef ENCRYPTIONMANAGER_H
#define ENCRYPTIONMANAGER_H

#include <string>
#include <array>


class EncryptionManager
{
private:
    static std::string toB64(const unsigned char* data, size_t n);

public:
    EncryptionManager();

    std::string hashMasterPassword(const std::string& plainText);

    bool verifyMasterPassword(const std::string& storedHash, const std::string& attempt);

    std::string deriveKeyFromMasterPasswordB64(const std::string& password, const std::string& kdfSaltB64);

    std::string EncryptionManager::generateKdfSalt();

    std::string encryptPasswordEntry(const std::string& plaintext, const std::string& keyB64);
    std::string decryptPasswordEntry(const std::string& blobB64, const std::string& keyB64);

};

#endif // ENCRYPTIONMANAGER_H
