#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QDialog>

QT_BEGIN_NAMESPACE
class QLabel;
class QLineEdit;
class QPushButton;
class QCheckBox;
QT_END_NAMESPACE

// LoginDialog provides both Login and Signup UIs.
// Signals:
//  - loginRequested(username, password)
//  - signupRequested(username, password)
class LoginDialog : public QDialog {
    Q_OBJECT
public:
    explicit LoginDialog(QWidget* parent = nullptr);

    // If you want to query the fields after exec():
    QString username() const;
    QString password() const;
    bool isSignupMode() const;

signals:
    void loginRequested(const QString& username, const QString& password);
    void signupRequested(const QString& username, const QString& password);

private slots:
    void onSubmit();
    void onToggleMode();
    void onShowPasswordToggled(bool checked);

private:
    void setupUi();
    void updateUiForMode();

    QLabel* titleLabel_;
    QLineEdit* usernameEdit_;
    QLineEdit* passwordEdit_;
    QLineEdit* confirmPasswordEdit_;
    QCheckBox* showPasswordCheck_;
    QPushButton* submitButton_;
    QPushButton* toggleModeButton_;

    bool signupMode_ = false;
};

#endif // LOGINDIALOG_H
