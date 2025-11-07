#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QDialog>

QT_BEGIN_NAMESPACE
class QLabel;
class QLineEdit;
class QPushButton;
class QCheckBox;
QT_END_NAMESPACE

class ApplicationContext;
class AuthenticationManager;
class UserManager;

class LoginDialog : public QDialog {
    Q_OBJECT
public:
    explicit LoginDialog(QWidget* parent = nullptr, ApplicationContext* ctx = nullptr, AuthenticationManager* auth = nullptr, UserManager* uMgr = nullptr);

    // If you want to query the fields after exec():
    QString username() const;
    QString password() const;
    bool isSignupMode() const;

//signals:
  //  void loginRequested(const QString& username, const QString& password);
    //void signupRequested(const QString& username, const QString& password);

private slots:
    void onSubmit();
    void onToggleMode();
    void onShowPasswordToggled(bool checked);

private:
    ApplicationContext* ctx_{nullptr};
    AuthenticationManager* auth_{nullptr};
    UserManager* uMgr_{nullptr};

    void setupUi();
    void updateUiForMode();

    QLabel* titleLabel_{nullptr};
    QLineEdit* usernameEdit_{nullptr};
    QLineEdit* passwordEdit_{nullptr};
    QLineEdit* confirmPasswordEdit_{nullptr};
    QCheckBox* showPasswordCheck_{nullptr};
    QPushButton* submitButton_{nullptr};
    QPushButton* toggleModeButton_{nullptr};

    bool signupMode_{false};
};

#endif // LOGINDIALOG_H
