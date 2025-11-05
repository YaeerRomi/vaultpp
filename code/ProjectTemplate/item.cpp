#include "item.h"
#include <iostream>


using namespace std;

//Constructor
Item::Item(const string& title, const string& username, const string& password, const string& url, const string& notes)
    : title(title), username(username), password(password), url(url), notes(notes) {}

// Getters
string Item::getTitle() const {
    return title;
}

string Item::getUsername() const {
    return username;
}

string Item::getPassword() const {
    return password;
}

string Item::getURL() const {
    return url;
}

string Item::getNotes() const {
    return notes;
}

void Item::display() {
    std::cout << this->getTitle() << std::endl;
}
