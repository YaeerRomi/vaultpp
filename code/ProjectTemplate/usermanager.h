#ifndef USERMANAGER_H
#define USERMANAGER_H

#include <User.h>

class UserManager
{
public:
    UserManager();

    User CreateUser();

    bool ChangeUserPassword(std::string oldPassword, std::string newPassword);

    bool DeleteUser();

    bool computeUserLockout(User currentUser);

    // Getters
    User getUser(std::string loginID);

    std::string getUserKey();

    std::string getHashedPassword();
};

#endif // USERMANAGER_H
