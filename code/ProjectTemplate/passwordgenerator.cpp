#include "passwordgenerator.h"
#include <stdexcept>
#include <algorithm>

PasswordGenerator::PasswordGenerator(const Options& options) : options_(options) {

    //seed the rng
    std::random_device rd;
    rng_ = std::mt19937_64(rd());

    buildAlphabets();
}

void PasswordGenerator::buildAlphabets(){
    lowercase_ = "abcdefghijklmnopqrstuvwxyz";
    uppercase_ = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    digits_    = "0123456789";
    symbols_   = "!@#$%^&*()-_=+[]{};:,.<>?/\\|";

    alphabet_.clear();

    if (options_.useLowercase) alphabet_ += lowercase_;
    if (options_.useUppercase) alphabet_ += uppercase_;
    if (options_.useDigits)    alphabet_ += digits_;
    if (options_.useSymbols)   alphabet_ += symbols_;

    if (alphabet_.empty()) {
        throw std::runtime_error("PasswordGenerator: at least one character set must be enabled");
    }
}

std::size_t PasswordGenerator::randomIndex(std::size_t maxExclusive) {
    if (maxExclusive == 0) {
        throw std::runtime_error("PasswordGenerator: randomIndex called with maxExclusive == 0");
    }
    std::uniform_int_distribution<std::size_t> dist(0, maxExclusive - 1);
    return dist(rng_);
}

char PasswordGenerator::randomFrom(const std::string& charset) {
    if (charset.empty()) {
        throw std::runtime_error("PasswordGenerator: empty charset");
    }
    auto idx = randomIndex(charset.size());
    return charset[idx];
}

void PasswordGenerator::shuffleInPlace(std::string& s) {
    if (s.size() <= 1) return;

    //Fisher–Yates
    for (std::size_t i = s.size() - 1; i > 0; --i) {
        std::size_t j = randomIndex(i + 1);
        std::swap(s[i], s[j]);
    }
}

std::string PasswordGenerator::generate(int length) {
    // Clamp to min/max
    if (length < options_.minLength) {
        length = options_.minLength;
    }
    if (length > options_.maxLength) {
        length = options_.maxLength;
    }

    // Count enabled categories
    int categories = 0;
    if (options_.useLowercase) ++categories;
    if (options_.useUppercase) ++categories;
    if (options_.useDigits)    ++categories;
    if (options_.useSymbols)   ++categories;

    if (categories == 0) {
        throw std::runtime_error("PasswordGenerator: no categories enabled");
    }

    std::string result;
    result.reserve(static_cast<std::size_t>(length));

    // Step A: one from each enabled category
    if (options_.useLowercase) result.push_back(randomFrom(lowercase_));
    if (options_.useUppercase) result.push_back(randomFrom(uppercase_));
    if (options_.useDigits)    result.push_back(randomFrom(digits_));
    if (options_.useSymbols)   result.push_back(randomFrom(symbols_));

    // Step B: fill the rest from the combined alphabet
    int remaining = length - categories;
    for (int i = 0; i < remaining; ++i) {
        result.push_back(randomFrom(alphabet_));
    }

    // Step C: shuffle so the guaranteed chars aren't always at the front
    shuffleInPlace(result);

    // Step D: ensure first character is NOT a symbol (if possible)
    auto isSymbolChar = [this](char c) -> bool {
        return !symbols_.empty() &&
               symbols_.find(c) != std::string::npos;
    };

    if (!result.empty() && options_.useSymbols && isSymbolChar(result[0])) {
        // Try to swap with a non-symbol later in the string
        bool swapped = false;
        for (std::size_t i = 1; i < result.size(); ++i) {
            if (!isSymbolChar(result[i])) {
                std::swap(result[0], result[i]);
                swapped = true;
                break;
            }
        }

        if (!swapped) {
            // All characters are symbols, but we want a non-symbol first
            // Build an alphabet of non-symbol categories (if any enabled)
            std::string nonSymbolAlphabet;
            if (options_.useLowercase) nonSymbolAlphabet += lowercase_;
            if (options_.useUppercase) nonSymbolAlphabet += uppercase_;
            if (options_.useDigits)    nonSymbolAlphabet += digits_;

            if (!nonSymbolAlphabet.empty()) {
                // Force the first character to a non-symbol
                result[0] = randomFrom(nonSymbolAlphabet);
            }
            // If nonSymbolAlphabet is empty, it means user enabled ONLY symbols.
            // In that case it's impossible to satisfy "no symbol first char"
            // without overriding their choice, so we just leave it as-is.
        }
    }
    return result;
}
