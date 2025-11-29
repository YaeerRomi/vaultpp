#ifndef PASSWORDANALYZER_H
#define PASSWORDANALYZER_H

#include <string>

class PasswordAnalyzer
{
public:
    enum class Category{None,VeryWeak,Weak,Fair,FairlyStrong,Strong,VeryStrong};

    PasswordAnalyzer();

    Category analyze(const std::string &pw);

    int score() const;
    Category category() const;
    static std::string categoryToString(Category c);

private:
    std::string pwd_;
    int score_ = 0;


    void reset();
    int lengthScore(const std::string &pw) const;
    int detectVariety(const std::string &pw) const;
    int scoreVariety(const std::string &pw) const;
    bool isSequence(const std::string &pw, int min_run = 4) const;
    bool isRepeating(const std::string &pw) const;
    bool isYear(const std::string &pw) const;
    static Category scoreToCategory(int score);

};

#endif // PASSWORDANALYZER_H
