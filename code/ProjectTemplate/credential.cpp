#include "credential.h"
#include <iostream>


using namespace std;

//Constructor
Credential::Credential(const string& title, const string& username, const string& password, const string& url, const string& notes)
    : title(title), username(username), password(password), url(url), notes(notes) {}

// Getters
string Credential::getTitle() const {
    return title;
}

string Credential::getUsername() const {
    return username;
}

string Credential::getPassword() const {
    return password;
}

string Credential::getURL() const {
    return url;
}

string Credential::getNotes() const {
    return notes;
}

void Credential::display() {
    std::cout << this->getTitle() << std::endl;
}
