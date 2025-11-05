#include <QCoreApplication>
#include <QSqlError>
#include <QSqlQuery>
#include <QString>
#include <QVariant>

#include <exception>
#include <iostream>
#include <string>

#include "databasemanager.h"
#include "encryptionmanager.h"

namespace {

std::string promptLine(const std::string& label, bool allowEmpty = false) {
    std::string input;

    while (true) {
        std::cout << label;
        if (allowEmpty) {
            std::cout << " (leave blank to skip)";
        }
        std::cout << ": " << std::flush;

        if (!std::getline(std::cin, input)) {
            throw std::runtime_error("Failed to read from stdin");
        }

        if (!input.empty() || allowEmpty) {
            return input;
        }

        std::cout << "Input cannot be empty. Try again.\n";
    }
}

void printSqlError(const std::string& context, const QSqlQuery& query) {
    const auto err = query.lastError();
    if (err.isValid()) {
        std::cerr << context << " failed: "
                  << err.text().toStdString() << '\n';
    }
}

} // namespace

int main(int argc, char* argv[]) {
    QCoreApplication app(argc, argv);

    try {
        EncryptionManager encryptionManager;
        [[maybe_unused]] DatabaseManager databaseManager;

        std::cout << "=== Password Manager Test Harness ===\n\n";

        // Encryption tests
        const std::string masterPassword = promptLine("Enter master password to hash");
        const std::string masterHash = encryptionManager.hashMasterPassword(masterPassword);
        std::cout << "Stored master hash: " << masterHash << '\n';

        const std::string attempt = promptLine("Re-enter password for verification (blank to reuse)", true);
        const std::string attemptValue = attempt.empty() ? masterPassword : attempt;
        const bool verified = encryptionManager.verifyMasterPassword(masterHash, attemptValue);
        std::cout << (verified ? "[+] Password verification succeeded.\n"
                               : "[-] Password verification FAILED.\n");

        const std::string kdfSaltB64 = encryptionManager.generateKdfSalt();
        std::cout << "Generated KDF salt (base64): " << kdfSaltB64 << '\n';

        const std::string derivedKeyB64 =
            encryptionManager.deriveKeyFromMasterPasswordB64(masterPassword, kdfSaltB64);
        std::cout << "Derived key (base64): " << derivedKeyB64 << '\n';

        const std::string secretToEncrypt = promptLine("Secret to encrypt with derived key");
        const std::string encryptedSecret =
            encryptionManager.encryptPasswordEntry(secretToEncrypt, derivedKeyB64);
        std::cout << "Encrypted secret (base64): " << encryptedSecret << '\n';

        const std::string decryptedSecret =
            encryptionManager.decryptPasswordEntry(encryptedSecret, derivedKeyB64);
        std::cout << "Decrypted secret: " << decryptedSecret << '\n';

        if (decryptedSecret == secretToEncrypt) {
            std::cout << "[+] Encryption round-trip verified.\n\n";
        } else {
            std::cout << "[-] Encryption round-trip mismatch!\n\n";
        }

        // Database population tests
        std::cout << "=== Database Population ===\n";
        const std::string loginId = promptLine("Application login ID to store");

        qint64 userId = -1;
        QSqlQuery insertUserQuery;
        insertUserQuery.prepare("INSERT INTO users (login_id, hashed_password) VALUES (?, ?)");
        insertUserQuery.addBindValue(QString::fromStdString(loginId));
        insertUserQuery.addBindValue(QString::fromStdString(masterHash));

        if (!insertUserQuery.exec()) {
            printSqlError("Insert user", insertUserQuery);

            QSqlQuery lookupQuery;
            lookupQuery.prepare("SELECT id, hashed_password FROM users WHERE login_id = ?");
            lookupQuery.addBindValue(QString::fromStdString(loginId));

            if (!lookupQuery.exec()) {
                printSqlError("Lookup existing user", lookupQuery);
                return 1;
            }

            if (lookupQuery.next()) {
                userId = lookupQuery.value(0).toLongLong();
                const std::string storedHash = lookupQuery.value(1).toString().toStdString();
                if (storedHash != masterHash) {
                    std::cout << "Warning: stored hash differs from this run's hash.\n";
                }
                std::cout << "Using existing user with id " << userId << ".\n";
            } else {
                std::cout << "No existing user to continue with. Exiting.\n";
                return 1;
            }
        } else {
            userId = insertUserQuery.lastInsertId().toLongLong();
            std::cout << "[+] Inserted user with id " << userId << ".\n";
        }

        const std::string credTitle = promptLine("Credential title");
        const std::string credUsername = promptLine("Credential username");
        const std::string credPassword = promptLine("Credential password (will be encrypted)");
        const std::string credUrl = promptLine("Credential URL", true);
        const std::string credNotes = promptLine("Credential notes", true);

        const std::string encryptedCredentialPassword =
            encryptionManager.encryptPasswordEntry(credPassword, derivedKeyB64);

        QSqlQuery insertCredentialQuery;
        insertCredentialQuery.prepare(
            "INSERT INTO credentials (user_id, title, username, url, password, notes) "
            "VALUES (?, ?, ?, ?, ?, ?)");
        insertCredentialQuery.addBindValue(QVariant::fromValue(userId));
        insertCredentialQuery.addBindValue(QString::fromStdString(credTitle));
        insertCredentialQuery.addBindValue(QString::fromStdString(credUsername));
        insertCredentialQuery.addBindValue(QString::fromStdString(credUrl));
        insertCredentialQuery.addBindValue(QString::fromStdString(encryptedCredentialPassword));
        insertCredentialQuery.addBindValue(QString::fromStdString(credNotes));

        if (insertCredentialQuery.exec()) {
            std::cout << "[+] Credential stored (encrypted password saved as base64).\n";
        } else {
            printSqlError("Insert credential", insertCredentialQuery);
        }

        QSqlQuery fetchCredentialsQuery;
        fetchCredentialsQuery.prepare(
            "SELECT id, title, username, url, password, notes "
            "FROM credentials WHERE user_id = ? ORDER BY id DESC");
        fetchCredentialsQuery.addBindValue(QVariant::fromValue(userId));

        if (!fetchCredentialsQuery.exec()) {
            printSqlError("Fetch credentials", fetchCredentialsQuery);
            return 1;
        }

        std::cout << "\nRetrieved credentials for user " << loginId << ":\n";
        bool anyRows = false;
        while (fetchCredentialsQuery.next()) {
            anyRows = true;
            const auto credentialId = fetchCredentialsQuery.value("id").toLongLong();
            const auto title = fetchCredentialsQuery.value("title").toString().toStdString();
            const auto username = fetchCredentialsQuery.value("username").toString().toStdString();
            const auto url = fetchCredentialsQuery.value("url").toString().toStdString();
            const auto encryptedPasswordB64 =
                fetchCredentialsQuery.value("password").toString().toStdString();
            const auto notes = fetchCredentialsQuery.value("notes").toString().toStdString();

            std::string decryptedPassword;
            try {
                decryptedPassword =
                    encryptionManager.decryptPasswordEntry(encryptedPasswordB64, derivedKeyB64);
            } catch (const std::exception& ex) {
                decryptedPassword = std::string("<decrypt failed: ") + ex.what() + ">";
            }

            std::cout << "ID: " << credentialId << "\n"
                      << "  Title   : " << title << "\n"
                      << "  Username: " << username << "\n"
                      << "  URL     : " << (url.empty() ? "(none)" : url) << "\n"
                      << "  Password: " << decryptedPassword << "\n"
                      << "  Notes   : " << (notes.empty() ? "(none)" : notes) << "\n\n";
        }

        if (!anyRows) {
            std::cout << "(No credentials stored yet.)\n";
        }

    } catch (const std::exception& ex) {
        std::cerr << "Fatal error: " << ex.what() << '\n';
        return 1;
    }

    return 0;
}
