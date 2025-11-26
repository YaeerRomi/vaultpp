#ifndef PASSWORDGENERATOR_H
#define PASSWORDGENERATOR_H

#include <string>
#include <random>

class PasswordGenerator
{
public:
    struct Options {
        bool useLowercase;
        bool useUppercase;
        bool useDigits;
        bool useSymbols;
        int  minLength;
        int  maxLength;

        Options()
            : useLowercase(true),
            useUppercase(true),
            useDigits(true),
            useSymbols(true),
            minLength(4),
            maxLength(64)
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
    std::size_t randomIndex(std::size_t maxExclusive);
    void shuffleInPlace(std::string& s);
};

#endif // PASSWORDGENERATOR_H
