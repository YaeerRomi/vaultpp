#include "user.h"

/*
#include <string>

using namespace std;

std::string username_;          // the user's name
std::string masterHash_;        // hashed password (never store raw)
std::string loginId_;            //
std::string keyB64_;
int lockoutDuration;


User::User(std::string username, std::string masterPassword)
    : username_(std::move(username)),
    masterHash_(masterPassword) {
    if (username_.empty()) throw std::invalid_argument("Username cannot be empty");
    if (masterPassword.empty()) throw std::invalid_argument("Password cannot be empty");
}

/*
