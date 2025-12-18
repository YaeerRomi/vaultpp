#ifndef PASSWORDGENERATOR_H
#define PASSWORDGENERATOR_H

#include <string>
#include <random>

/**
 * @brief The PasswordGenerator class creates random passwords.
 *
 * Uses the Mersenne Twister 64-bit engine (mt19937_64) for high-quality randomness.
 */
class PasswordGenerator
{
public:
    struct Options {
        // Configuration options for password generation
        bool use_lowercase;
        bool use_uppercase;
        bool use_digits;
        bool use_symbols;
        int  min_length;
        int  max_length;

        // Default settings: all charsets enabled, length 4-64
        Options()
            : use_lowercase(true),
            use_uppercase(true),
            use_digits(true),
            use_symbols(true),
            min_length(4),
            max_length(64)
        {}
    };

    // Constructor accepts options to configure the generator
    explicit PasswordGenerator(const Options& options = Options{});

    // Main method to generate a password of a specific length
    std::string generate(int length);

private:
    Options options_;

    // Charset pools
    std::string lowercase_;
    std::string uppercase_;
    std::string digits_;
    std::string symbols_;
    std::string alphabet_;

    // Random Number Generator engine
    std::mt19937_64 rng_;

    // Helpers
    // Constructs the alphabet string based on options
    void buildAlphabets();

    // Picks one char from a specific set
    char randomFrom(const std::string& charset);

    // Returns random index [0, max)
    std::size_t randomIndex(std::size_t max_exclusive);

    // Fisher-Yates shuffle implementation
    void shuffleInPlace(std::string& s);
};

#endif // PASSWORDGENERATOR_H
