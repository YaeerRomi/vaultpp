#ifndef ITEM_H
#define ITEM_H
#pragma once

#include <string>

class Item {
private:
    std::string title;
    std::string username;
    std::string password;
    std::string url;
    std::string note;

public:
    Item(const std::string& title,
         const std::string& username,
         const std::string& password,
         const std::string& url,
         const std::string& note);

    // Getters
    std::string getTitle() const;
    std::string getPassword() const;
    std::string getUsername() const;
    std::string getURL() const;
    std::string getNote() const;

    // Setters
    bool setTitle(const std::string& newTitle);
    bool setUsername(const std::string& newUsername);
    bool setPassword(const std::string& newPassword);
    bool setURL(const std::string& newURL);
    bool setNote(const std::string& newNotes);

    // Display
    void display() const;
};

#endif // ITEM_H
