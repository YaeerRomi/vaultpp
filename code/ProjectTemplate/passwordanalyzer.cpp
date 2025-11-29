#include "passwordanalyzer.h"

#include <algorithm>
#include <cctype>
#include <vector>

PasswordAnalyzer::PasswordAnalyzer() = default;

PasswordAnalyzer::Category PasswordAnalyzer::analyze(const std::string &pw) {
    reset();
    pwd_ = pw;

    if (pw.empty()) {
        score_ = 0;
        return Category::None;
    }

    int total = 0;

    const int lenScore      = lengthScore(pw);
    const int presenceScore = detectVariety(pw);
    const int densityScore  = scoreVariety(pw);

    total += lenScore;
    total += presenceScore;
    total += densityScore;

    //Penalties for predictable patterns
    if (isSequence(pw))  total -= 15;
    if (isRepeating(pw)) total -= 10;
    if (isYear(pw))      total -= 10;

    // Extra penalty if password only uses ONE character class
    bool hasLower  = false;
    bool hasUpper  = false;
    bool hasDigit  = false;
    bool hasSymbol = false;

    for (unsigned char c : pw) {
        if (std::islower(c))      hasLower  = true;
        else if (std::isupper(c)) hasUpper  = true;
        else if (std::isdigit(c)) hasDigit  = true;
        else                      hasSymbol = true;
    }

    int types = (hasLower + hasUpper + hasDigit + hasSymbol);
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
    return 46 + std::min(14, (len - 14) * 2); // 15→48, 16→50, ... up to max 60
}

int PasswordAnalyzer::detectVariety(const std::string &pw) const {
    bool hasLower  = false;
    bool hasUpper  = false;
    bool hasDigit  = false;
    bool hasSymbol = false;

    for (unsigned char c : pw) {
        if (std::islower(c)) {
            hasLower = true;
        } else if (std::isupper(c)) {
            hasUpper = true;
        } else if (std::isdigit(c)) {
            hasDigit = true;
        } else {
            hasSymbol = true;
        }
    }

    int types = 0;
    if (hasLower)  ++types;
    if (hasUpper)  ++types;
    if (hasDigit)  ++types;
    if (hasSymbol) ++types;

    // 0–4 types -> 0–20 points
    return types * 5;
}

int PasswordAnalyzer::scoreVariety(const std::string &pw) const {
    int lowerCount  = 0;
    int upperCount  = 0;
    int digitCount  = 0;
    int symbolCount = 0;

    for (unsigned char c : pw) {
        if (std::islower(c))      ++lowerCount;
        else if (std::isupper(c)) ++upperCount;
        else if (std::isdigit(c)) ++digitCount;
        else                      ++symbolCount;
    }

    // Cap each contribution so one class can't dominate.
    int score = 0;
    score += std::min(10, lowerCount);   // max 10
    score += std::min(10, upperCount);   // max 10
    score += std::min(10, digitCount);   // max 10
    score += std::min(10, symbolCount);  // max 10

    // Max 40 from density; combined with length+presence this will usually land in 0–90 before penalties.
    return score;
}

bool PasswordAnalyzer::isSequence(const std::string &pw, int min_run) const {
    if (pw.size() < static_cast<std::size_t>(min_run)) {return false;}

    std::vector<std::pair<std::string, size_t>> found_sequences;
    int n = pw.length();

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

PasswordAnalyzer::Category PasswordAnalyzer::scoreToCategory(int score) {
    if (score < 0)    return Category::None;
    if (score < 15)   return Category::VeryWeak;
    if (score < 35)   return Category::Weak;
    if (score < 50)   return Category::Fair;
    if (score < 65)   return Category::FairlyStrong;
    if (score < 80)   return Category::Strong;
    return Category::VeryStrong;
}
