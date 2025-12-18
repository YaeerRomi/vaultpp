#include "passwordanalyzer.h"

#include <algorithm>
#include <cctype>
#include <vector>

PasswordAnalyzer::PasswordAnalyzer() = default;

// Analyzes the password and computes the total score
PasswordAnalyzer::Category PasswordAnalyzer::analyze(const std::string &pw) {
    reset();
    pwd_ = pw;

    if (pw.empty()) {
        score_ = 0;
        return Category::None;
    }

    int total = 0;

    // Calculate scores
    const int len_score      = lengthScore(pw);
    const int presence_score = detectVariety(pw);
    const int density_score  = scoreVariety(pw);

    total += len_score;
    total += presence_score;
    total += density_score;

    //Penalties for predictable patterns
    if (isSequence(pw))  total -= 15;
    if (isRepeating(pw)) total -= 10;
    if (isYear(pw))      total -= 10;

    // Extra penalty if password only uses one character class
    bool has_lower  = false;
    bool has_upper  = false;
    bool has_digit  = false;
    bool has_symbol = false;

    for (unsigned char c : pw) {
        if (std::islower(c))      has_lower  = true;
        else if (std::isupper(c)) has_upper  = true;
        else if (std::isdigit(c)) has_digit  = true;
        else                      has_symbol = true;
    }

    int types = (has_lower + has_upper + has_digit + has_symbol);

    // Penalty: If only 1 type of character is used
    if (types == 1) {
        total -= 15;
    }

    // Clamp into [0, 100] and save
    if (total < 0)   total = 0;
    if (total > 100) total = 100;

    score_ = total;
    return category();
}

int PasswordAnalyzer::score() const {
    return score_;
}

PasswordAnalyzer::Category PasswordAnalyzer::category() const {
    return scoreToCategory(score_);
}

// Converts the enum category to a human-readable string for UI display
std::string PasswordAnalyzer::categoryToString(Category c) {
    switch (c) {
    case Category::VeryWeak:     return "Very Weak";
    case Category::Weak:         return "Weak";
    case Category::Fair:         return "Fair";
    case Category::FairlyStrong: return "Fairly Strong";
    case Category::Strong:       return "Strong";
    case Category::VeryStrong:   return "Very Strong";
    default:                     return "";
    }
}

void PasswordAnalyzer::reset() {
    pwd_.clear();
    score_ = 0;
}

// Returns a score based on password length (longer is better)
int PasswordAnalyzer::lengthScore(const std::string &pw) const {
    const int len = static_cast<int>(pw.size());

    if (len < 6) {
        // Super short passwords: 0..15
        return len * 3;            // 0,3,6,9,12,15
    }
    if (len <= 10) {
        // 6–10: 18..34
        return 18 + (len - 6) * 4; // 6→18, 7→22, 8→26, 9→30, 10→34
    }
    if (len <= 14) {
        // 11–14: 37..46
        return 34 + (len - 10) * 3; // 11→37, 12→40, 13→43, 14→46
    }

    // 15+ chars: up to ~60
    return 46 + std::min(14, (len - 14) * 2); // 15→48, 16→50, up to max 60
}

// Returns points: +5 for every new character type used (max 20)
int PasswordAnalyzer::detectVariety(const std::string &pw) const {
    bool has_lower  = false;
    bool has_upper  = false;
    bool has_digit  = false;
    bool has_symbol = false;

    for (unsigned char c : pw) {
        if (std::islower(c)) {
            has_lower = true;
        } else if (std::isupper(c)) {
            has_upper = true;
        } else if (std::isdigit(c)) {
            has_digit = true;
        } else {
            has_symbol = true;
        }
    }

    int types = 0;
    if (has_lower)  ++types;
    if (has_upper)  ++types;
    if (has_digit)  ++types;
    if (has_symbol) ++types;

    // 0–4 types -> 0–20 points
    return types * 5;
}

// Returns points: Rewards using multiple characters of each type
int PasswordAnalyzer::scoreVariety(const std::string &pw) const {
    int lower_count  = 0;
    int upper_count  = 0;
    int digit_count  = 0;
    int symbol_count = 0;

    for (unsigned char c : pw) {
        if (std::islower(c))      ++lower_count;
        else if (std::isupper(c)) ++upper_count;
        else if (std::isdigit(c)) ++digit_count;
        else                      ++symbol_count;
    }

    // Cap each contribution so one class can't dominate.
    int score = 0;
    score += std::min(10, lower_count);   // max 10
    score += std::min(10, upper_count);   // max 10
    score += std::min(10, digit_count);   // max 10
    score += std::min(10, symbol_count);  // max 10

    // Max 40 from density
    return score;
}

// Detects repeated sequences/patterns like "abcabc"
bool PasswordAnalyzer::isSequence(const std::string &pw, int min_run) const {
    if (pw.size() < static_cast<std::size_t>(min_run)) {return false;}

    std::vector<std::pair<std::string, size_t>> found_sequences;
    int n = pw.length();

    // Check for immediate repetition of substrings
    for (int len = 1; len <= n / 2; ++len) {
        for (int i = 0; i <= n - 2 * len; ++i) {
            std::string pattern = pw.substr(i, len);
            std::string next_segment = pw.substr(i + len, len);

            if (pattern == next_segment) {
                found_sequences.push_back({pattern + pattern, i});
            }
        }
    }

    return found_sequences.size() > 0;
}

// Detects if a character repeats 3 or more times consecutively like "aaa"
bool PasswordAnalyzer::isRepeating(const std::string &pw) const {
    if (pw.empty()) return false;

    char current_char = pw[0];
    int count = 1;

    for (size_t i = 1; i < pw.size(); ++i) {
        if (pw[i] == current_char) {
            ++count;
            if (count >= 3) {
                return true;
            }
        } else {
            current_char = pw[i];
            count = 1;
        }
    }

    return false;
}

// Detects years (1900-2099) inside the password
bool PasswordAnalyzer::isYear(const std::string &pw) const {
    if (pw.size() < 4) return false;

    for (size_t i = 0; i + 3 < pw.size(); ++i) {
        // Check four consecutive digits
        if (std::isdigit(static_cast<unsigned char>(pw[i]))   &&
            std::isdigit(static_cast<unsigned char>(pw[i+1])) &&
            std::isdigit(static_cast<unsigned char>(pw[i+2])) &&
            std::isdigit(static_cast<unsigned char>(pw[i+3]))) {

            int y = (pw[i]   - '0') * 1000 +
                    (pw[i+1] - '0') * 100  +
                    (pw[i+2] - '0') * 10   +
                    (pw[i+3] - '0');

            if (y >= 1900 && y <= 2099) {
                return true;
            }
        }
    }

    return false;
}

// Maps numerical score to Category enum
PasswordAnalyzer::Category PasswordAnalyzer::scoreToCategory(int score) {
    if (score < 0)    return Category::None;
    if (score < 15)   return Category::VeryWeak;
    if (score < 35)   return Category::Weak;
    if (score < 50)   return Category::Fair;
    if (score < 65)   return Category::FairlyStrong;
    if (score < 80)   return Category::Strong;
    return Category::VeryStrong;
}
