#include "logindialog.h"
#include "applicationcontext.h"
#include "vaultcontroller.h"

#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QCheckBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>

LoginDialog::LoginDialog(QWidget* parent, ApplicationContext* ctx, VaultController* controller)
    : QDialog(parent), ctx_(ctx), controller_(controller)
{
    setupUi();
    setWindowTitle("VAULT++ — LOGIN / SIGN-UP");
    setFixedSize(420, 240);

    // Apply light palette consistent with the main app
    QString qss = R"(
        QDialog { background: #ffffff; }
        QLabel { color: #0f172a; }
        QLineEdit {
            background: #ffffff;
            color: #0f172a;
            border: 1px solid #cbd5e1;
            border-radius: 8px;
            padding: 6px;
            font-size: 14px;
        }
        QCheckBox { color: #0f172a; }
        QCheckBox::indicator {
            width: 14px;
            height: 14px;
            border: 1px solid #cbd5e1;
            border-radius: 3px;
            background: #f8fafc;
        }
        QCheckBox::indicator:checked {
            background: #0364D3;
            border-color: #0364D3;
        }
        QPushButton#submitBtn {
            background: #0364D3;
            color: white;
            border: none;
            padding: 8px 12px;
            border-radius: 8px;
            font-weight: 600;
        }
        QPushButton#submitBtn:hover { background: #0572EC; }
        QPushButton#toggleBtn {
            background: #e2e8f0;
            color: #0f172a;
            border: 1px solid #cbd5e1;
            padding: 8px 12px;
            border-radius: 8px;
            font-weight: 600;
        }
    )";
    setStyleSheet(qss);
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
    titleLabel_ = new QLabel("WLECOME TO VAULT++", this);
    titleLabel_->setStyleSheet("font-size:18px;font-weight:600;color:#2B5D6B;");
    main->addWidget(titleLabel_, 0, Qt::AlignHCenter);

    usernameEdit_ = new QLineEdit(this);
    usernameEdit_->setPlaceholderText("Username");

    passwordEdit_ = new QLineEdit(this);
    passwordEdit_->setPlaceholderText("Master Password");
    passwordEdit_->setEchoMode(QLineEdit::Password);

    confirmPasswordEdit_ = new QLineEdit(this);
    confirmPasswordEdit_->setPlaceholderText("Confirm Password");
    confirmPasswordEdit_->setEchoMode(QLineEdit::Password);

    showPasswordCheck_ = new QCheckBox("Show Password", this);
    connect(showPasswordCheck_, &QCheckBox::toggled, this, &LoginDialog::onShowPasswordToggled);

    main->addWidget(usernameEdit_);
    main->addWidget(passwordEdit_);
    main->addWidget(confirmPasswordEdit_);
    main->addWidget(showPasswordCheck_);

    QHBoxLayout* buttons = new QHBoxLayout();
    toggleModeButton_ = new QPushButton("SIGNUP", this);
    toggleModeButton_->setObjectName("toggleBtn");
    connect(toggleModeButton_, &QPushButton::clicked, this, &LoginDialog::onToggleMode);

    submitButton_ = new QPushButton("LOGIN", this);
    submitButton_->setObjectName("submitBtn");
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
        titleLabel_->setText("CREATE A VAULT++ ACCOUNT");
        confirmPasswordEdit_->show();
        submitButton_->setText("Sign-up");
        toggleModeButton_->setText("Login");
    } else {
        titleLabel_->setText("WELCOME TO VAULT++");
        confirmPasswordEdit_->hide();
        submitButton_->setText("Login");
        toggleModeButton_->setText("Sign-up");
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

        if (!controller_ || !controller_->signup(uname.toStdString(), pwd.toStdString())) {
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
        if (!controller_) {
            QMessageBox::warning(this, "Login Failed", "No controller available.");
            return;
        }

        auto result = controller_->login(uname.toStdString(), pwd.toStdString());
        if (!result.success) {
            QString detail = QString::fromStdString(result.message);
            QMessageBox::warning(this, "Login Failed", detail.isEmpty() ? "Invalid credentials." : detail);
            return;
        }

        accept();
    }
}
