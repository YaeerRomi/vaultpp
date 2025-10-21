#include "usermanager.h"

UserManager::UserManager() {}

User CreateUser() {
    return User();
}

bool ChangeUserPassword(std::string oldPassword, std::string newPassword);

bool DeleteUser();

bool computeUserLockout(User currentUser);

// Getters
User getUser(std::string loginID);

std::string getUserKey() {

}

std::string getHashedPassword() {

}
