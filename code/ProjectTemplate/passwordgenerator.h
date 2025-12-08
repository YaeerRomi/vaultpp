#ifndef PASSWORDGENERATOR_H
#define PASSWORDGENERATOR_H

#include <string>
#include <random>

class PasswordGenerator
{
public:
    struct Options {
        bool use_lowercase;
        bool use_uppercase;
        bool use_digits;
        bool use_symbols;
        int  min_length;
        int  max_length;

        Options()
            : use_lowercase(true),
            use_uppercase(true),
            use_digits(true),
            use_symbols(true),
            min_length(4),
            max_length(64)
        {}
    };

    explicit PasswordGenerator(const Options& options = Options{});

    std::string generate(int length);

private:
    Options options_;

    std::string lowercase_;
    std::string uppercase_;
    std::string digits_;
    std::string symbols_;
    std::string alphabet_;


    std::mt19937_64 rng_;

    void buildAlphabets();
    char randomFrom(const std::string& charset);
    std::size_t randomIndex(std::size_t max_exclusive);
    void shuffleInPlace(std::string& s);
};

#endif // PASSWORDGENERATOR_H
