#ifndef PASSWORDANALYZER_H
#define PASSWORDANALYZER_H

#include <string>

/**
 * @brief The PasswordAnalyzer class evaluates password strength.
 *
 * It calculates a numerical score (0-100) and maps it to a Category.
 * Checks for length, character variety, patterns, and repetitions.
 */
class PasswordAnalyzer
{
public:
    // Enum representing the strength level of the password
    enum class Category{None,VeryWeak,Weak,Fair,FairlyStrong,Strong,VeryStrong};

    PasswordAnalyzer();

    // Main analysis method. Calculates score and returns the category.
    Category analyze(const std::string &pw);

    // Getters for the results of the last analysi
    int score() const;
    Category category() const;

    // Helper to convert Category enum to a display string
    static std::string categoryToString(Category c);

private:
    std::string pwd_;
    int score_ = 0;

    void reset();

    // Scoring components
    int lengthScore(const std::string &pw) const;
    int detectVariety(const std::string &pw) const;
    int scoreVariety(const std::string &pw) const;

    // Penalty checks
    bool isSequence(const std::string &pw, int min_run = 4) const;
    bool isRepeating(const std::string &pw) const;
    bool isYear(const std::string &pw) const;
    static Category scoreToCategory(int score);

};

#endif // PASSWORDANALYZER_H
