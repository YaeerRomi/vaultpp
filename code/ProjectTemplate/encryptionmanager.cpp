/**
 * encryptionmanager.cpp
 * * Implementation of cryptographic operations using libsodium.
 * * Algorithms used:
 * - Password Hashing: Argon2id (crypto_pwhash)
 * - Symmetric Encryption: XChaCha20-Poly1305 (AEAD)
 * - Encoding: Base64 (variant original)
 * * This file handles the low-level memory management for C-style sodium arrays.
 */

#include "encryptionmanager.h"
#include <sodium.h>
#include <stdexcept>
#include <vector>
#include <cstring>
#include <array>

// --- Helper Function Base 64 Converters ---

std::string EncryptionManager::toB64(const unsigned char* data, size_t n) {
    // Allocation size macro from libsodium
    std::string out(sodium_base64_ENCODED_LEN(n, sodium_base64_VARIANT_ORIGINAL), '\0');

    sodium_bin2base64(out.data(), out.size(), data, n, sodium_base64_VARIANT_ORIGINAL);

    // Remove null terminator added by C-function
    if (!out.empty() && out.back() == '\0')
        out.pop_back();

    return out;
}

std::vector<unsigned char> EncryptionManager::fromB64(const std::string& b64) {
    std::vector<unsigned char> buf(b64.size());
    size_t real_len = 0;

    // Attempt decoding; strict validation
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
        // Critical error: Crypto library failed to load
        throw std::runtime_error("libsodium initialization failed");
    }
}

EncryptionManager& EncryptionManager::getInstance() {
    static EncryptionManager inst;
    return inst;
}

std::string EncryptionManager::hashMasterPassword (const std::string& plain_text) {
    char out[crypto_pwhash_STRBYTES];

    // Ops Limit and Mem Limit set to MODERATE to balance security vs performance
    if (crypto_pwhash_str(out,
                          plain_text.c_str(), plain_text.size(),
                          crypto_pwhash_OPSLIMIT_MODERATE,
                          crypto_pwhash_MEMLIMIT_MODERATE) != 0) {
        throw std::runtime_error("password hashing failed (OOM?)");
    }

    return std::string(out);
}

bool EncryptionManager::verifyMasterPassword(const std::string& stored_hash, const std::string& attempt) {
    // Constant-time verification
    int result = crypto_pwhash_str_verify(stored_hash.c_str(), attempt.c_str(), attempt.size());
    return result == 0;
}

std::string EncryptionManager::generateKdfSalt() {
    unsigned char salt[crypto_pwhash_SALTBYTES];
    randombytes_buf(salt, sizeof(salt));
    return toB64(salt, sizeof(salt));
}


std::string EncryptionManager::deriveKeyFromMasterPasswordB64(
    const std::string& password, const std::string& kdf_salt_b64)
{
    auto salt = fromB64(kdf_salt_b64);
    if (salt.size() != crypto_pwhash_SALTBYTES)
        throw std::invalid_argument("KDF salt must be crypto_pwhash_SALTBYTES");

    // Derive a fixed-size key deterministically from the password + salt
    std::array<unsigned char, 32> key{};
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


std::string EncryptionManager::encryptPasswordEntry(const std::string& plaintext, const std::string& key_b64) {
    // 1. Decode key
    auto key = fromB64(key_b64);
    if (key.size() != crypto_aead_xchacha20poly1305_ietf_KEYBYTES) {
        throw std::invalid_argument("encryptPasswordEntry: bad key size");
    }

    // 2. Generate Random Nonce (Must be unique for every encryption)
    unsigned char nonce[crypto_aead_xchacha20poly1305_ietf_NPUBBYTES];
    randombytes_buf(nonce, sizeof(nonce));

    // 3. Prepare Buffer (Size = Message + Authentication Tag)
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
            ad, 0ULL, // No additional data (AD)
            nsec, nonce, k) != 0) {

        throw std::runtime_error("AEAD encrypt failed");
    }
    ciphertext.resize(static_cast<size_t>(clen));

    // 4. Combine Nonce + Ciphertext so we can decrypt later
    std::vector<unsigned char> blob;
    blob.reserve(sizeof(nonce) + ciphertext.size());
    blob.insert(blob.end(), nonce, nonce + sizeof(nonce));
    blob.insert(blob.end(), ciphertext.begin(), ciphertext.end());

    // 5. Return as Base64
    std::string out(sodium_base64_ENCODED_LEN(blob.size(), sodium_base64_VARIANT_ORIGINAL), '\0');
    sodium_bin2base64(out.data(), out.size(), blob.data(), blob.size(), sodium_base64_VARIANT_ORIGINAL);

    if (!out.empty() && out.back() == '\0') out.pop_back();
    return out;
}

std::string EncryptionManager::decryptPasswordEntry(const std::string& blob_b64, const std::string& key_b64) {
    auto key = fromB64(key_b64);
    if (key.size() != crypto_aead_xchacha20poly1305_ietf_KEYBYTES) {
        throw std::invalid_argument("decryptPasswordEntry: bad key size");
    }

    auto blob = fromB64(blob_b64);

    const size_t NONCE_LEN = crypto_aead_xchacha20poly1305_ietf_NPUBBYTES;
    const size_t MAC_LEN   = crypto_aead_xchacha20poly1305_ietf_ABYTES;

    // Sanity check: Blob must contain at least a nonce and a MAC tag
    if (blob.size() < NONCE_LEN + MAC_LEN) {
        throw std::invalid_argument("decryptPasswordEntry: blob too small");
    }

    // Extract Nonce from the beginning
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
