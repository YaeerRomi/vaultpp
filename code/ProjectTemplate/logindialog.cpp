#include "logindialog.h"
#include "applicationcontext.h"
#include "authenticationmanager.h"
#include "usermanager.h"
#include "user.h"

#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QCheckBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>

LoginDialog::LoginDialog(QWidget* parent, ApplicationContext* ctx, AuthenticationManager* auth, UserManager* uMgr)
    : QDialog(parent), ctx_(ctx), auth_(auth), uMgr_(uMgr)
{
    setupUi();
    setWindowTitle("ENCRYP — Login / Signup");
    setFixedSize(420, 240);
}

QString LoginDialog::username() const {
    return usernameEdit_ ? usernameEdit_->text() : QString();
}

QString LoginDialog::password() const {
    return passwordEdit_ ? passwordEdit_->text() : QString();
}

bool LoginDialog::isSignupMode() const {
    return signupMode_;
}

void LoginDialog::setupUi() {
    QVBoxLayout* main = new QVBoxLayout(this);
    titleLabel_ = new QLabel("Welcome to ENCRYP", this);
    titleLabel_->setStyleSheet("font-size:18px;font-weight:600;color:#2B5D6B;");
    main->addWidget(titleLabel_, 0, Qt::AlignHCenter);

    usernameEdit_ = new QLineEdit(this);
    usernameEdit_->setPlaceholderText("Username");
    usernameEdit_->setStyleSheet("color:#000000");

    passwordEdit_ = new QLineEdit(this);
    passwordEdit_->setPlaceholderText("Master Password");
    passwordEdit_->setStyleSheet("color:#000000");
    passwordEdit_->setEchoMode(QLineEdit::Password);

    confirmPasswordEdit_ = new QLineEdit(this);
    confirmPasswordEdit_->setStyleSheet("color:#000000");
    confirmPasswordEdit_->setPlaceholderText("Confirm Password");
    confirmPasswordEdit_->setEchoMode(QLineEdit::Password);

    showPasswordCheck_ = new QCheckBox("Show password", this);
    connect(showPasswordCheck_, &QCheckBox::toggled, this, &LoginDialog::onShowPasswordToggled);

    main->addWidget(usernameEdit_);
    main->addWidget(passwordEdit_);
    main->addWidget(confirmPasswordEdit_);
    main->addWidget(showPasswordCheck_);

    QHBoxLayout* buttons = new QHBoxLayout();
    toggleModeButton_ = new QPushButton("Switch to Signup", this);
    connect(toggleModeButton_, &QPushButton::clicked, this, &LoginDialog::onToggleMode);

    submitButton_ = new QPushButton("Login", this);
    submitButton_->setDefault(true);
    connect(submitButton_, &QPushButton::clicked, this, &LoginDialog::onSubmit);

    buttons->addWidget(toggleModeButton_);
    buttons->addStretch();
    buttons->addWidget(submitButton_);
    main->addLayout(buttons);

    // start in login mode
    updateUiForMode();
}

void LoginDialog::updateUiForMode() {
    if (signupMode_) {
        titleLabel_->setText("Create a Vault account");
        confirmPasswordEdit_->show();
        submitButton_->setText("Sign up");
        toggleModeButton_->setText("Switch to Login");
    } else {
        titleLabel_->setText("Welcome to Vault");
        confirmPasswordEdit_->hide();
        submitButton_->setText("Login");
        toggleModeButton_->setText("Switch to Signup");
    }
}

void LoginDialog::onToggleMode() {
    signupMode_ = !signupMode_;
    // clear fields when switching to avoid accidental reuse
    passwordEdit_->clear();
    confirmPasswordEdit_->clear();
    updateUiForMode();
}

void LoginDialog::onShowPasswordToggled(bool checked) {
    passwordEdit_->setEchoMode(checked ? QLineEdit::Normal : QLineEdit::Password);
    confirmPasswordEdit_->setEchoMode(checked ? QLineEdit::Normal : QLineEdit::Password);
}

void LoginDialog::onSubmit() {
    if (!ctx_) {
        QMessageBox::critical(this, "Internal Error", "No application context available.");
        return;
    }

    const QString uname = username();
    const QString pwd = password();

    if (uname.isEmpty() || pwd.isEmpty()) {
        QMessageBox::warning(this, "Missing Fields", "Please enter both username and password.");
        return;
    }

    if (signupMode_) {
        if (!confirmPasswordEdit_->text().isEmpty() &&
            pwd != confirmPasswordEdit_->text()) {
            QMessageBox::warning(this, "Password Mismatch", "Passwords do not match.");
            return;
        }

        if (!uMgr_->CreateUser(uname.toStdString(), pwd.toStdString())) {
            QMessageBox::warning(this, "Signup failed", "User may already exist.");
            return;
        }

        QMessageBox::information(this, "Signup Success", "Account created. Please log in.");
        signupMode_ = false;
        updateUiForMode();
        passwordEdit_->clear();
        confirmPasswordEdit_->clear();
    } else {
        // Login
        bool ok = auth_->isValidLogin(uname.toStdString(), pwd.toStdString());
        if (!ok) {
            QMessageBox::warning(this, "Login Failed", "Invalid Credentials.");
            return;
        }

        User loginUser;
        loginUser.setUsername(uname.toStdString());
        if (!uMgr_ || !uMgr_->LoadUser(loginUser)) {
            QMessageBox::critical(this, "Login Failed", "Could not load user profile.");
            return;
        }

        accept();
    }
}
