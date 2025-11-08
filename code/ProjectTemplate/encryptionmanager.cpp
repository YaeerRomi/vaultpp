#include "encryptionmanager.h"
#include <sodium.h>
#include <stdexcept>
#include <vector>
#include <cstring>
#include <QDebug>

// Helper Function Base 64 Converters
std::string EncryptionManager::toB64(const unsigned char* data, size_t n) {
    std::string out(sodium_base64_ENCODED_LEN(n, sodium_base64_VARIANT_ORIGINAL), '\0');

    sodium_bin2base64(out.data(), out.size(), data, n, sodium_base64_VARIANT_ORIGINAL);

    if (!out.empty() && out.back() == '\0')
        out.pop_back();

    return out;
}

std::vector<unsigned char> EncryptionManager::fromB64(const std::string& b64) {
    std::vector<unsigned char> buf(b64.size());
    size_t real_len = 0;
    if (sodium_base642bin(buf.data(), buf.size(),
                          b64.c_str(), b64.size(),
                          nullptr, &real_len, nullptr,
                          sodium_base64_VARIANT_ORIGINAL) != 0) {
        throw std::invalid_argument("Invalid base64 input");
    }
    buf.resize(real_len);
    return buf;
}


EncryptionManager::EncryptionManager() {
    if (sodium_init() < 0) {
        // sodium_init returns -1 on failure; throwing is fine for fatal init problems
        throw std::runtime_error("libsodium initialization failed");
    }
}

EncryptionManager& EncryptionManager::getInstance() {
    static EncryptionManager inst;
    return inst;
}

std::string EncryptionManager::hashMasterPassword (const std::string& plaintext) {
    char out[crypto_pwhash_STRBYTES];

    if (crypto_pwhash_str(out,
                          plaintext.c_str(), plaintext.size(),
                          crypto_pwhash_OPSLIMIT_MODERATE,
                          crypto_pwhash_MEMLIMIT_MODERATE) != 0) {
        throw std::runtime_error("password hashing failed (OOM?)");
    }

    return std::string(out);
}

bool EncryptionManager::verifyMasterPassword(const std::string& storedHash, const std::string& attempt) {
    qDebug() << "Stored hash:" << QString::fromStdString(storedHash);
    qDebug() << "Attempt password:" << QString::fromStdString(attempt);

    int result = crypto_pwhash_str_verify(storedHash.c_str(), attempt.c_str(), attempt.size());
    qDebug() << "Verification result:" << result;

    return result == 0;
}

std::string EncryptionManager::generateKdfSalt() {
    unsigned char salt[crypto_pwhash_SALTBYTES]; // 16 bytes
    randombytes_buf(salt, sizeof(salt));
    return toB64(salt, sizeof(salt));
}


std::string EncryptionManager::deriveKeyFromMasterPasswordB64(
    const std::string& password, const std::string& kdfSaltB64)
{
    auto salt = fromB64(kdfSaltB64);
    if (salt.size() != crypto_pwhash_SALTBYTES)
        throw std::invalid_argument("KDF salt must be crypto_pwhash_SALTBYTES");

    std::array<unsigned char, 32> key{}; // AES-256 size
    if (crypto_pwhash(key.data(), key.size(),
                      password.c_str(), password.size(),
                      salt.data(),
                      crypto_pwhash_OPSLIMIT_MODERATE,
                      crypto_pwhash_MEMLIMIT_MODERATE,
                      crypto_pwhash_ALG_DEFAULT) != 0) {
        throw std::runtime_error("key derivation failed (OOM?)");
    }
    return toB64(key.data(), key.size());
}


std::string EncryptionManager::encryptPasswordEntry(const std::string& plaintext, const std::string& keyB64) {

    // Decode key (32 bytes)
    auto key = fromB64(keyB64);
    if (key.size() != crypto_aead_xchacha20poly1305_ietf_KEYBYTES) {
        throw std::invalid_argument("encryptPasswordEntry: bad key size");
    }

    // Random Nonce (unique per encryption)
    unsigned char nonce[crypto_aead_xchacha20poly1305_ietf_NPUBBYTES];
    randombytes_buf(nonce, sizeof(nonce));

    // Ciphertext
    std::vector<unsigned char> ciphertext(plaintext.size() + crypto_aead_xchacha20poly1305_ietf_ABYTES);

    unsigned long long clen = 0;
    const unsigned char* m   = reinterpret_cast<const unsigned char*>(plaintext.data());
    const unsigned long long mlen = static_cast<unsigned long long>(plaintext.size());
    const unsigned char* ad  = nullptr;
    const unsigned char* nsec= nullptr;
    const unsigned char* k   = key.data();

    if (crypto_aead_xchacha20poly1305_ietf_encrypt(
            ciphertext.data(), &clen,
            m,  mlen,
            ad, 0ULL,
            nsec, nonce, k) != 0) {

        throw std::runtime_error("AEAD encrypt failed");
    }
    ciphertext.resize(static_cast<size_t>(clen));

    // Build encrypted string
    std::vector<unsigned char> blob;
    blob.reserve(sizeof(nonce) + ciphertext.size());
    blob.insert(blob.end(), nonce, nonce + sizeof(nonce));
    blob.insert(blob.end(), ciphertext.begin(), ciphertext.end());

    // Base64 helper
    std::string out(sodium_base64_ENCODED_LEN(blob.size(), sodium_base64_VARIANT_ORIGINAL), '\0');
    sodium_bin2base64(out.data(), out.size(), blob.data(), blob.size(), sodium_base64_VARIANT_ORIGINAL);
    if (!out.empty() && out.back() == '\0') out.pop_back();
    return out;
}

std::string EncryptionManager::decryptPasswordEntry(const std::string& blobB64, const std::string& keyB64) {

    auto key = fromB64(keyB64);
    if (key.size() != crypto_aead_xchacha20poly1305_ietf_KEYBYTES) {
        throw std::invalid_argument("decryptPasswordEntry: bad key size");
    }

    auto blob = fromB64(blobB64);

    const size_t NONCE_LEN = crypto_aead_xchacha20poly1305_ietf_NPUBBYTES; // 24 bytes
    const size_t MAC_LEN   = crypto_aead_xchacha20poly1305_ietf_ABYTES;    // 16 bytes

    if (blob.size() < NONCE_LEN + MAC_LEN) {
        throw std::invalid_argument("decryptPasswordEntry: blob too small");
    }

    const unsigned char* nonce = blob.data();
    const unsigned char* ciphertext = blob.data() + NONCE_LEN;
    size_t ciphertext_len = blob.size() - NONCE_LEN;

    std::string plaintext;
    plaintext.resize(ciphertext_len - MAC_LEN);

    unsigned long long plaintext_len = 0ULL;


    if (crypto_aead_xchacha20poly1305_ietf_decrypt(
        reinterpret_cast<unsigned char*>(&plaintext[0]),
        &plaintext_len,
        nullptr,
        ciphertext, static_cast<unsigned long long>(ciphertext_len),
        nullptr, 0ULL,
        nonce,
            key.data()) != 0) {

        throw std::runtime_error("AEAD auth failed");
    }

    plaintext.resize(static_cast<size_t>(plaintext_len));
    return plaintext;
}


