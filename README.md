# Vault++ Password Vault

Vault++ is our Object-Oriented Programming assignment project: a desktop password vault built with **Qt 6** and **libsodium**.  
The application offers authenticated access to an encrypted database of credentials with a modern UI powered by Qt Widgets and custom controllers.

Demo video: https://youtu.be/fRSouFSL_SI

---

## Table of Contents
1. [Features](#features)
2. [Architecture Overview](#architecture-overview)
3. [Requirements](#requirements)
4. [Setup & Build](#setup--build)
   - [Qt Creator](#qt-creator)
   - [Command Line (qmake)](#command-line-qmake)
5. [Running the App](#running-the-app)
6. [Project Structure](#project-structure)
7. [Deliverable 3: Video](#deliverable2-video)

---

## Features
- **Secure Authentication** – Password hashing and verification through libsodium (Argon2id).
- **Encrypted Vault Items** – Each password entry is encrypted with a per-user key derived from the master password.
- **MVC-inspired UI** – A `VaultController` facade mediates between Qt UI widgets and the persistence layer.
- **SQLite Persistence** – Data is stored locally inside `database/vault.db` and automatically created on first run.
- **Cross‑platform** – Builds with Qt 6 on macOS, Linux, and Windows.

---

## Architecture Overview
- **VaultController** centralizes login, signup, and CRUD operations so the UI never talks directly to low-level managers.
- **ApplicationContext** keeps the current authenticated user (including decrypted items) available to the UI.
- **DatabaseManager** owns the SQLite connection and schema creation.
- **EncryptionManager** (libsodium) handles hashing, key derivation, and XChaCha20-Poly1305 encryption.

---

## Requirements

| Dependency            | Version / Notes                                                                 |
|-----------------------|----------------------------------------------------------------------------------|
| Qt                    | 6.5+ (project developed with Qt 6.10). Includes Qt Widgets and Qt SQL modules.   |
| C++ Toolchain         | C++17 capable compiler (MSVC, clang, or gcc).                                   |
| libsodium             | 1.0.19+ shared library and headers.                                             |
| SQLite                | Bundled with Qt (no manual install required).                                   |

---

## Setup & Build

### Qt Creator
1. Open **Qt Creator** → *Open Project...* → select `code/ProjectTemplate/ProjectTemplate.pro`.
2. Configure a kit (Qt 6 + your compiler) when prompted.
3. `Build` → `Run`. Qt Creator handles qmake, building, and launching.

---

## Running the App
1. Launch the executable produced in the build directory (Qt Creator will do this automatically).
2. On first run, create a new account via the **Signup** tab. This writes the user record into `database/vault.db`.
3. Log in with the same credentials. After authentication, the main window loads decrypted items for the user.
4. Use “+ New Item” to create entries; saving encrypts credentials with your derived key.

The database lives inside the build tree (e.g., `build/Qt_6_10_0_for_macOS-Debug/ProjectTemplate.app/Contents/MacOS/database`). Delete `vault.db` to reset the vault.

---

## Project Structure
```
code/ProjectTemplate/
├── applicationcontext.*            // current user & config
├── authenticationmanager.*         // login verification
├── databasemanager.*               // SQLite helper
├── encryptionmanager.*             // libsodium wrapper
├── item*, user*                    // data models
├── itemmanager.*                   // CRUD + encryption per user
├── userfactory.*                   // creates User instances & handles credential generation
├── usermanager.*                   // manages user lifecycle, persistence, & bridging module
├── logindialog.*, mainwindow.*     // UI widgets
├── vaultcontroller.*               // facade/presenter between UI & managers
├── main.cpp                        // app entry, wiring
└── ProjectTemplate.pro             // qmake project file
```

## Deliverable 3: Video
https://youtu.be/fRSouFSL_SI
