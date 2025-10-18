#include "encryptionmanager.h"
#include <sodium.h>
#include <stdexcept>
#include <vector>
#include <cstring>

// Helper Function Base 64 Converters
static std::string toB64(const unsigned char* data, size_t n) {
    std::string out(sodium_base64_ENCODED_LEN(n, sodium_base64_VARIANT_ORIGINAL), '\0');

    sodium_bin2base64(out.data(), out.size(), data, n, sodium_base64_VARIANT_ORIGINAL);

    if (!out.empty() && out.back() == '\0')
        out.pop_back();

    return out;
}

static std::vector<unsigned char> fromB64(const std::string& b64) {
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
    return crypto_pwhash_argon2id_str_verify(storedHash.c_str(), attempt.c_str(), attempt.size() == 0);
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
    if (keyB64.size() != crypto_aead_xchacha20poly1305_ietf_KEYBYTES)
        throw std::invalid_argument("bad key size");

    // Base64 decode blob → NONCE || CIPHERTEXT
    std::vector<unsigned char> blob(blobB64.size());
    size_t real_len = 0;
    if (sodium_base642bin(blob.data(), blob.size(),
                          blobB64.c_str(), blobB64.size(),
                          nullptr, &real_len, nullptr,
                          sodium_base64_VARIANT_ORIGINAL) != 0) {
        throw std::invalid_argument("invalid base64");
    }
    blob.resize(real_len);

    // blob layout = NONCE (24) || CIPHERTEXT_AND_TAG
    const size_t NONCE_LEN = crypto_aead_xchacha20poly1305_ietf_NPUBBYTES;   // 24
    const size_t MAC_LEN   = crypto_aead_xchacha20poly1305_ietf_ABYTES;      // 16

    if (blob.size() < NONCE_LEN + MAC_LEN) {
        throw std::invalid_argument("decryptPasswordEntry: blob too small");
    }


    const unsigned char* nonce = blob.data();
    const unsigned char* c     = blob.data() + NONCE_LEN;
    const unsigned long long clen = static_cast<unsigned long long>(blob.size() - NONCE_LEN);

    // --- Prepare output plaintext buffer ---
    std::string plaintext;
    plaintext.resize(clen - MAC_LEN);

    // --- Variable style same as encryption ---
    unsigned long long mlen = 0ULL;
    unsigned char* m = reinterpret_cast<unsigned char*>(&plaintext[0]);
    const unsigned char* ad = nullptr;
    const unsigned char* nsec = nullptr;
    const unsigned char* k = key.data();



    // --- Decrypt ---
    if (crypto_aead_xchacha20poly1305_ietf_decrypt(
        m, &mlen,
        nsec,
        c, clen,
        ad, 0ULL,
        nonce,
        key) != 0) {

        throw std::runtime_error("AEAD auth failed ");
    }

    plaintext.resize(static_cast<size_t>(plen));
    return plaintext;
}


