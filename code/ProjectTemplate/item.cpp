#include "item.h"
#include "encryptionmanager.h"

//Constructor
Item::Item( const int id,
            const std::string& title,
            const std::string& username,
            const std::string& password,
            const std::string& url,
            const std::string& note)
    : id_(id), title_(title), username_(username), password_(password), url_(url), note_(note)
{}

// Getters
int Item::getId() const {return id_;}
std::string Item::getTitle() const {return title_;}
std::string Item::getUsername() const {return username_;}
std::string Item::getPassword() const {return password_;}
std::string Item::getURL() const {return url_;}
std::string Item::getNote()  const {return note_;}

// Setters
bool Item::setId(int new_id) {
    if (!new_id) return false;
    id_ = new_id;
    return true;
}
bool Item::setTitle(const std::string& new_title) {
    if (new_title.empty()) return false;
    title_ = new_title;
    return true;
}
bool Item::setUsername(const std::string& new_username) {
    if (new_username.empty()) return false;
    username_ = new_username;
    return true;
}
bool Item::setPassword(const std::string& new_password) {
    if (new_password.empty()) return false;
    password_ = new_password; //
    return true;
}
bool Item::setURL(const std::string& new_url) {
    if (new_url.empty()) return false;
    url_ = new_url;
    return true;
}
bool Item::setNote(const std::string& new_note) {
    if (new_note.empty()) return false;
    note_ = new_note;
    return true;
}

void Item::display() const {
    // Intentionally left blank to avoid writing to standard output.
}
