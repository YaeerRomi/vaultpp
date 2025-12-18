#include "passwordgenerator.h"
#include <stdexcept>
#include <algorithm>

PasswordGenerator::PasswordGenerator(const Options& options) : options_(options) {

    // Seed the random number generator with a hardware random device
    std::random_device rd;
    rng_ = std::mt19937_64(rd());

    buildAlphabets();
}

// Constructs the combined string alphabet based on selected flags
void PasswordGenerator::buildAlphabets(){
    lowercase_ = "abcdefghijklmnopqrstuvwxyz";
    uppercase_ = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    digits_    = "0123456789";
    symbols_   = "!@#$%^&*()-_=+[]{};:,.<>?/\\|";

    alphabet_.clear();

    if (options_.use_lowercase) alphabet_ += lowercase_;
    if (options_.use_uppercase) alphabet_ += uppercase_;
    if (options_.use_digits)    alphabet_ += digits_;
    if (options_.use_symbols)   alphabet_ += symbols_;

    if (alphabet_.empty()) {
        throw std::runtime_error("PasswordGenerator: at least one character set must be enabled");
    }
}

// Returns a random index in range [0, max_exclusive)
std::size_t PasswordGenerator::randomIndex(std::size_t max_exclusive) {
    if (max_exclusive == 0) {
        throw std::runtime_error("PasswordGenerator: randomIndex called with max_exclusive == 0");
    }
    std::uniform_int_distribution<std::size_t> dist(0, max_exclusive - 1);
    return dist(rng_);
}

// Returns a random character from the provided string
char PasswordGenerator::randomFrom(const std::string& charset) {
    if (charset.empty()) {
        throw std::runtime_error("PasswordGenerator: empty charset");
    }
    auto idx = randomIndex(charset.size());
    return charset[idx];
}

// Implements the Fisher–Yates shuffle algorithm to randomize string character positions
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
    if (length < options_.min_length) {
        length = options_.min_length;
    }
    if (length > options_.max_length) {
        length = options_.max_length;
    }

    // Count enabled categories
    int categories = 0;
    if (options_.use_lowercase) ++categories;
    if (options_.use_uppercase) ++categories;
    if (options_.use_digits)    ++categories;
    if (options_.use_symbols)   ++categories;

    if (categories == 0) {
        throw std::runtime_error("PasswordGenerator: no categories enabled");
    }

    std::string result;
    result.reserve(static_cast<std::size_t>(length));

    // One from each enabled category
    if (options_.use_lowercase) result.push_back(randomFrom(lowercase_));
    if (options_.use_uppercase) result.push_back(randomFrom(uppercase_));
    if (options_.use_digits)    result.push_back(randomFrom(digits_));
    if (options_.use_symbols)   result.push_back(randomFrom(symbols_));

    // Fill the rest from the combined alphabet
    int remaining = length - categories;
    for (int i = 0; i < remaining; ++i) {
        result.push_back(randomFrom(alphabet_));
    }

    // Shuffle so the guaranteed chars aren't always at the front
    shuffleInPlace(result);

    // Ensure first character is not a symbol (if possible)
    auto is_symbol_char = [this](char c) -> bool {
        return !symbols_.empty() &&
               symbols_.find(c) != std::string::npos;
    };

    if (!result.empty() && options_.use_symbols && is_symbol_char(result[0])) {
        // Try to swap with a non-symbol later in the string
        bool swapped = false;
        for (std::size_t i = 1; i < result.size(); ++i) {
            if (!is_symbol_char(result[i])) {
                std::swap(result[0], result[i]);
                swapped = true;
                break;
            }
        }

        if (!swapped) {
            // All characters are symbols, but we want a non-symbol first
            // Build an alphabet of non-symbol categories (if any enabled)
            std::string non_symbol_alphabet;
            if (options_.use_lowercase) non_symbol_alphabet += lowercase_;
            if (options_.use_uppercase) non_symbol_alphabet += uppercase_;
            if (options_.use_digits)    non_symbol_alphabet += digits_;

            if (!non_symbol_alphabet.empty()) {
                // Force the first character to a non-symbol
                result[0] = randomFrom(non_symbol_alphabet);
            }
            /* If non_symbol_alphabet is empty, it means user enabled ONLY symbols.
             * In that case it's impossible to satisfy "no symbol first char" without overriding their choice
             * So we just leave it as-is.
             */
}
    }
    return result;
}
