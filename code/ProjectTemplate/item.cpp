#include "item.h"
#include "encryptionmanager.h"
#include <iostream>


using namespace std;

//Constructor
Item::Item( const int id,
            const std::string& title,
            const std::string& username,
            const std::string& password,
            const std::string& url,
            const std::string& note)
    : id_(id), title(title), username(username), password(password), url(url), note(note)
{}

// Getters
int Item::getId() const {return id_;}
std::string Item::getTitle() const {return title;}
std::string Item::getUsername() const {return username;}
std::string Item::getPassword() const {return password;}
std::string Item::getURL() const {return url;}
std::string Item::getNote()  const {return note;}

// Setters
bool Item::setId(int newId) {
    if (!newId) return false;
    id_ = newId;
    return true;
}
bool Item::setTitle(const std::string& newTitle) {
    if (newTitle.empty()) return false;
    title = newTitle;
    return true;
}
bool Item::setUsername(const std::string& newUsername) {
    if (newUsername.empty()) return false;
    username = newUsername;
    return true;
}
bool Item::setPassword(const std::string& newPassword) {
    if (newPassword.empty()) return false;
    password = newPassword; //
    return true;
}
bool Item::setURL(const std::string& newURL) {
    if (newURL.empty()) return false;
    url = newURL;
    return true;
}
bool Item::setNote(const std::string& newNote) {
    if (newNote.empty()) return false;
    note = newNote;
    return true;
}

void Item::display() const {
    std::cout <<"Title: " << getTitle()
              <<"Username: " << getUsername()
              <<"Password: " << getPassword()
              <<"URL: "     << getURL()
              <<"Note: "    << getNote()
              <<        std::endl;
}
