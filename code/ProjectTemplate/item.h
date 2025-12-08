#ifndef ITEM_H
#define ITEM_H
#pragma once

#include <string>

class Item {
private:
    int id_ = -1;
    std::string title_;
    std::string username_;
    std::string password_;
    std::string url_;
    std::string note_;

public:
    Item() = default;
    Item(int id,
         const std::string& title,
         const std::string& username,
         const std::string& password,
         const std::string& url,
         const std::string& note);

    // Getters
    int getId() const;
    std::string getTitle() const;
    std::string getPassword() const;
    std::string getUsername() const;
    std::string getURL() const;
    std::string getNote() const;

    // Setters
    bool setId(int id);
    bool setTitle(const std::string& new_title);
    bool setUsername(const std::string& new_username);
    bool setPassword(const std::string& new_password);
    bool setURL(const std::string& new_url);
    bool setNote(const std::string& new_note);

    // Display
    void display() const;
};

#endif // ITEM_H
