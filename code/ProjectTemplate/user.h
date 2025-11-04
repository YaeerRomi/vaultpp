#ifndef USER_H
#define USER_H

#include <string>

struct User {
    std::string username;
    std::string masterHash_;        // hashed password (never store raw)
    std::string keyB64_;
    int lockoutDuration = 0;
    int id = -1;

    User() = default;
    User(const std::string& u, const std::string& hash, const std::string& s, int id = -1)
        : username(u), masterHash_(hash), keyB64_(s), id(id) {}
};

#endif // USER_H
