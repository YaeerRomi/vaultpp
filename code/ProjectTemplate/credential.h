#ifndef CREDENTIAL_H
#define CREDENTIAL_H
#pragma once
#include <string>

class Credential {
private:
    std::string title;
    std::string username;
    std::string password;
    std::string url;
    std::string notes;
public:
    Credential(const std::string&, const std::string&, const std::string&, const std::string&, const std::string&);

    std::string getTitle() const;
    std::string getPassword() const;
    std::string getUsername() const;
    std::string getURL() const;
    std::string getNotes() const;
    void display() ;
};
#endif // CREDENTIALS_H
