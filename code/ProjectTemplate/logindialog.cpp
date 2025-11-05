#include "logindialog.h"
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QCheckBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>

LoginDialog::LoginDialog(QWidget* parent)
    : QDialog(parent),
    titleLabel_(nullptr),
    usernameEdit_(nullptr),
    passwordEdit_(nullptr),
    confirmPasswordEdit_(nullptr),
    showPasswordCheck_(nullptr),
    submitButton_(nullptr),
    toggleModeButton_(nullptr),
    signupMode_(false)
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
    titleLabel_ = new QLabel("Welcome to Vault", this);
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
    confirmPasswordEdit_->setPlaceholderText("Confirm Password (signup)");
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
    const QString user = usernameEdit_->text().trimmed();
    const QString pass = passwordEdit_->text();
    const QString pass2 = confirmPasswordEdit_->text();

    if (user.isEmpty() || pass.isEmpty()) {
        QMessageBox::warning(this, "Missing fields", "Please provide both username and password.");
        return;
    }

    if (signupMode_) {
        if (pass != pass2) {
            QMessageBox::warning(this, "Password mismatch", "Passwords do not match. Please retype.");
            passwordEdit_->clear();
            confirmPasswordEdit_->clear();
            // registerUser()
            return;
        }
        // emit signup signal for external handler (DB/Encryption)
        emit signupRequested(user, pass);
        accept(); // close dialog as success
    } else {
        // emit login signal for external authentication handler
        emit loginRequested(user, pass);
        // if verifyLogin {createUser}
        //

        accept(); // close dialog (AuthenticationManager should check credentials)
    }
}
