#include <gtest/gtest.h>
#include "passwordgenerator.h"
#include <algorithm>

// Test 1: Verify exact length generation
TEST(PasswordGeneratorTest, Generate_CorrectLength) {
    PasswordGenerator::Options opts;
    opts.min_length = 4;
    opts.max_length = 64;

    PasswordGenerator gen(opts);
    std::string pwd = gen.generate(16);

    EXPECT_EQ(pwd.length(), 16);
}

// Test 2: Edge Case - Clamp to Minimum Length
TEST(PasswordGeneratorTest, Generate_ClampsToMinLength) {
    PasswordGenerator::Options opts;
    opts.min_length = 8;

    PasswordGenerator gen(opts);
    // Request 1, should get 8
    std::string pwd = gen.generate(1);

    EXPECT_EQ(pwd.length(), 8);
}

// Test 3: Edge Case - Clamp to Maximum Length
TEST(PasswordGeneratorTest, Generate_ClampsToMaxLength) {
    PasswordGenerator::Options opts;
    opts.max_length = 12;

    PasswordGenerator gen(opts);
    // Request 100, should get 12
    std::string pwd = gen.generate(100);

    EXPECT_EQ(pwd.length(), 12);
}

// Test 4: Verify "One of Each" Guarantee
TEST(PasswordGeneratorTest, Generate_ContainsAllEnabledCategories) {
    PasswordGenerator::Options opts;
    opts.use_lowercase = true;
    opts.use_uppercase = true;
    opts.use_digits = true;
    opts.use_symbols = true;

    PasswordGenerator gen(opts);
    std::string pwd = gen.generate(20);

    bool hasLower = false, hasUpper = false, hasDigit = false, hasSymbol = false;

    for (char c : pwd) {
        if (islower(c)) hasLower = true;
        else if (isupper(c)) hasUpper = true;
        else if (isdigit(c)) hasDigit = true;
        else if (std::string("!@#$%^&*()-_=+[]{};:,.<>?/\\|").find(c) != std::string::npos) hasSymbol = true;
    }

    EXPECT_TRUE(hasLower) << "Password missing lowercase";
    EXPECT_TRUE(hasUpper) << "Password missing uppercase";
    EXPECT_TRUE(hasDigit) << "Password missing digits";
    EXPECT_TRUE(hasSymbol) << "Password missing symbols";
}

// Test 5: Verify First Character is NOT a Symbol
TEST(PasswordGeneratorTest, Generate_FirstCharNotSymbol) {
    PasswordGenerator::Options opts;
    opts.use_lowercase = true;
    opts.use_symbols = true;

    PasswordGenerator gen(opts);

    // Run multiple times to ensure the random shuffle never puts a symbol first
    for(int i=0; i < 50; ++i) {
        std::string pwd = gen.generate(10);
        char first = pwd[0];

        // Define symbols based on your implementation
        std::string symbols = "!@#$%^&*()-_=+[]{};:,.<>?/\\|";
        bool isSymbol = symbols.find(first) != std::string::npos;

        EXPECT_FALSE(isSymbol) << "First character should not be a symbol. Got: " << first;
    }
}

// Test 6: Verify behavior when ONLY symbols are enabled
TEST(PasswordGeneratorTest, Generate_OnlySymbols) {
    PasswordGenerator::Options opts;
    opts.use_lowercase = false;
    opts.use_uppercase = false;
    opts.use_digits = false;
    opts.use_symbols = true;

    PasswordGenerator gen(opts);
    std::string pwd = gen.generate(10);

    EXPECT_EQ(pwd.length(), 10);
    // Verify first char IS a symbol
    std::string symbols = "!@#$%^&*()-_=+[]{};:,.<>?/\\|";
    EXPECT_NE(symbols.find(pwd[0]), std::string::npos);
}

// Test 7: Verify Exception on Invalid Options
TEST(PasswordGeneratorTest, Constructor_ThrowsIfNoCategories) {
    PasswordGenerator::Options opts;
    opts.use_lowercase = false;
    opts.use_uppercase = false;
    opts.use_digits = false;
    opts.use_symbols = false;

    EXPECT_THROW({
        PasswordGenerator gen(opts);
    }, std::runtime_error);
}
