#ifndef USER_H
#define USER_H

#include <string>

class User
{
public:

    User() = default; // default empty user (needed for containers or loading from file)
    User(std::string loginId, std::string masterPassword); // creates a user and stores hashed password

    // Setters
    bool setMasterPassword();

    bool changeMasterPassword();

    void timeout();

    void logout();

private:
    std::string username_;          // the user's name
    std::string masterHash_;        // hashed password (never store raw)
    std::string loginId_;            //
    std::string keyB64_;
    int lockoutDuration;


};


#endif // USER_H
