#include "user.h"

#include <string>

using namespace std;


User::User(std::string username, std::string masterPassword)
    : username_(std::move(username)),
    masterHash_(masterPassword) {
    if (username_.empty()) throw std::invalid_argument("Username cannot be empty");
    if (masterPassword.empty()) throw std::invalid_argument("Password cannot be empty");
}

bool User::setMasterPassword() {

}

bool User::changeMasterPassword() {

}

void User::timeout() {

}

void User::logout() {

}





