#include "passwordanalyzer.h"

#include <algorithm>
#include <cctype>
#include <vector>

PasswordAnalyzer::PasswordAnalyzer() = default;

PasswordAnalyzer::Category PasswordAnalyzer::analyze(const std::string &pw) {
    reset();
    pwd_ = pw;

    if (pw.empty()) {
        return Category::None;
    }


    int total = lengthScore(pw);
    total += detectVariety(pw);
    total += scoreVariety(pw);


    // Penalties for predictable patterns.
    if (isSequence(pw)) total -= 10;
    if (isRepeating(pw)) total -= 10;
    if (isYear(pw)) total -= 10;

    score_ = std::max(0, total);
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
    case Category::VeryWeak:   return "Very Weak";
    case Category::Weak:       return "Weak";
    case Category::Fair:       return "Fair";
    case Category::Strong:     return "Strong";
    case Category::VeryStrong: return "Very Strong";
    default:                   return "None";
    }
}

void PasswordAnalyzer::reset() {
    pwd_.clear();
    score_ = 0;
}

int PasswordAnalyzer::lengthScore(const std::string &pw) const {
    int len = pw.length();

    if (len < 8) {
        return 0;
    }
    if (len >= 8 && len <= 64) {
        return std::min(50, (len - 6) * 4);
    }
    else {
        return 50;
    }

}

int PasswordAnalyzer::detectVariety(const std::string &pw) const {
    bool hasLower = false;
    bool hasUpper = false;
    bool hasDigit = false;
    bool hasSymbol = false;

    int score = 0;

    for (unsigned char c :  pw) {
        if (std::islower(c)) {hasLower = true;}
        if (std::isupper(c)) {hasUpper = true;}
        if (std::isdigit(c)) {hasDigit = true;}
        else {hasSymbol = true;}
    }

    if (hasLower) {score += 2;}
    if (hasUpper) {score +=4;}
    if (hasDigit) {score +=4;}
    if (hasSymbol) {score +=6;}

    return score;
}

int PasswordAnalyzer::scoreVariety(const std::string &pw) const {
    int score = 0;

    for (unsigned char c :  pw) {
        if (std::islower(c)) {score += 0;}
        if (std::isupper(c)) {score += 2;}
        if (std::isdigit(c)) {score += 2;}
        else {score += 4;}
    }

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
    char current_char = pw[0];
    int count = 1;

    for (size_t i = 1; i < pw.length(); i++) {
        if (pw[i] == current_char) {
            count++;
        } else {
            if (count >= 3) {
                return true;
            } else {
                current_char = pw[i];
            }
        }
    }

    return false;
}



bool PasswordAnalyzer::isYear(const std::string &pw) const {
    char current_char = pw[0];
    int count = 1;
    std::string year;

    for (size_t i = 1; i < pw.length(); i++) {
        if (pw[i] == current_char) {
            count++;
            year += pw[i];
        } else {
            if (count == 4 && std::stoi(year) >= 1800 && std::stoi(year) <= 2026) {
                return true;
            } else {
                current_char = pw[i];
            }
        }
    }

    return false;
}

PasswordAnalyzer::Category PasswordAnalyzer::scoreToCategory(int score) {
    if (score <= 0)   return Category::None;
    if (score < 6)    return Category::VeryWeak;
    if (score < 10)   return Category::Weak;
    if (score < 15)   return Category::Fair;
    if (score < 20)   return Category::Strong;
    return Category::VeryStrong;
}
