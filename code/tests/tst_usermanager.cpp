// code/tests/tst_usermanager.cpp
#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include "usermanager.h"
#include "databasemanager.h"
#include "encryptionmanager.h"
#include "applicationcontext.h"

using ::testing::Return;
using ::testing::_;

// --- MOCKS ---

class MockDatabaseManager : public DatabaseManager {
public:
    // Mocking the getUser method
    MOCK_METHOD(std::optional<User>, getUser, (const std::string&), ());

    // Mocking insertUser
    MOCK_METHOD(bool, insertUser, (const User&), ());

    // Mocking updateUser
    MOCK_METHOD(bool, updateUser, (const User&), ());
};

class MockEncryptionManager : public EncryptionManager {
public:
    MOCK_METHOD(std::string, hashMasterPassword, (const std::string&), ());
    MOCK_METHOD(std::string, generateKdfSalt, (), ());
    MOCK_METHOD(std::string, deriveKeyFromMasterPasswordB64, (const std::string&, const std::string&), ());
    MOCK_METHOD(bool, verifyMasterPassword, (const std::string&, const std::string&), ());
};

// --- TEST FIXTURE ---
class UserManagerTest : public ::testing::Test {
protected:
    ApplicationContext ctx;
    MockDatabaseManager mockDb;
    MockEncryptionManager mockEnc;
    UserManager* userManager;

    void SetUp() override {
        // "Isolation of units": We inject the mocks instead of real objects
        userManager = new UserManager(ctx, &mockDb, &mockEnc);
    }

    void TearDown() override {
        delete userManager;
    }
};

// --- TEST CASES ---

// Test: Verify CreateUser logic
TEST_F(UserManagerTest, CreateUser_Success) {
    std::string username = "testuser";
    std::string password = "password123";

    // Expectation: Check if user exists (return nullopt -> user does not exist)
    EXPECT_CALL(mockDb, getUser(username))
        .WillOnce(Return(std::nullopt))
        .WillOnce(Return(User(username, "", "")));

    // Expectation: Hashing and Salting
    EXPECT_CALL(mockEnc, hashMasterPassword(password)).WillOnce(Return("hashed_pw"));
    EXPECT_CALL(mockEnc, generateKdfSalt()).WillOnce(Return("random_salt"));
    EXPECT_CALL(mockEnc, deriveKeyFromMasterPasswordB64(_, _)).WillOnce(Return("derived_key"));

    // Expectation: Database Insert must be called
    EXPECT_CALL(mockDb, insertUser(_)).WillOnce(Return(true));

    // Run the actual function
    bool result = userManager->CreateUser(username, password);

    // Verify result
    EXPECT_TRUE(result);
}

TEST_F(UserManagerTest, LoadUser_Success) {
    // Setup
    std::string username = "existingUser";
    User dbUser(username, "hash", "salt");
    dbUser.setLockoutSeconds(120);

    // Expectation: Database returns the user
    EXPECT_CALL(mockDb, getUser(username))
        .WillOnce(Return(dbUser));

    // Execute
    User lookupUser;
    lookupUser.setUsername(username);
    bool result = userManager->LoadUser(lookupUser);

    // Verify
    EXPECT_TRUE(result);

    // Verify the ApplicationContext was updated
    auto currentUser = ctx.getCurrentUser();
    ASSERT_TRUE(currentUser.has_value());
    EXPECT_EQ(currentUser->getUsername(), username);
    EXPECT_EQ(currentUser->getLockoutSeconds(), 120);
}

TEST_F(UserManagerTest, LoadUser_NotFound) {
    std::string username = "ghostUser";

    // Expectation: Database returns nullopt (user not found)
    EXPECT_CALL(mockDb, getUser(username))
        .WillOnce(Return(std::nullopt));

    User lookupUser;
    lookupUser.setUsername(username);
    bool result = userManager->LoadUser(lookupUser);

    EXPECT_FALSE(result);
}

TEST_F(UserManagerTest, ChangeMasterPassword_Success) {
    // Setup: Context must already have a logged-in user
    User currentUser("testUser", "oldHash", "oldSalt");
    ctx.setCurrentUser(currentUser);

    std::string oldPass = "oldPass";
    std::string newPass = "newPass";

    // Expectation 1: Verify the OLD password hash
    EXPECT_CALL(mockEnc, verifyMasterPassword("oldHash", oldPass))
        .WillOnce(Return(true));

    // Expectation 2: Generate NEW credentials
    EXPECT_CALL(mockEnc, hashMasterPassword(newPass)).WillOnce(Return("newHash"));
    EXPECT_CALL(mockEnc, generateKdfSalt()).WillOnce(Return("newSalt"));
    EXPECT_CALL(mockEnc, deriveKeyFromMasterPasswordB64("newHash", "newSalt"))
        .WillOnce(Return("newKey"));

    // Expectation 3: Update the user in the Database
    // We capture the argument to verify the fields were actually updated
    EXPECT_CALL(mockDb, updateUser(_))
        .WillOnce([](const User& u) {
            EXPECT_EQ(u.getMasterHash(), "newHash");
            EXPECT_EQ(u.getKdfSalt(), "newSalt");
            EXPECT_EQ(u.getKey(), "newKey");
            return true;
        });

    // Execute
    bool result = userManager->changeMasterPassword(oldPass, newPass);

    // Verify
    EXPECT_TRUE(result);
    // Also verify the context is updated
    EXPECT_EQ(ctx.getCurrentUser()->getKey(), "newKey");
}

TEST_F(UserManagerTest, ChangeMasterPassword_Fail_WrongOldPassword) {
    User currentUser("testUser", "oldHash", "oldSalt");
    ctx.setCurrentUser(currentUser);

    // Expectation: Verify returns false
    EXPECT_CALL(mockEnc, verifyMasterPassword("oldHash", "wrongPass"))
        .WillOnce(Return(false));

    // Expectation: DB update should NEVER be called
    EXPECT_CALL(mockDb, updateUser(_)).Times(0);

    bool result = userManager->changeMasterPassword("wrongPass", "newPass");
    EXPECT_FALSE(result);
}

