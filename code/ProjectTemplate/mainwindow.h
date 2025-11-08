#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class QListWidget;
class QLabel;
class QLineEdit;
class QPushButton;

class ApplicationContext;
class DatabaseManager;
class EncryptionManager;
class UserManager;
class ItemManager;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr, ApplicationContext* ctx = nullptr, DatabaseManager* db = nullptr, EncryptionManager* enc = nullptr,
                        UserManager* uMgr = nullptr, ItemManager* iMgr = nullptr);

    // Programmatic API
    void addEntry(const QString &title,
                  const QString &username = QString(),
                  const QString &website  = QString(),
                  const QString &password = QString(),
                  int itemId = -1);

    void selectEntry(int index);

private slots:
    void onEntrySelected();
    void onNewItemClicked();
    void onEditClicked();
    void onSaveClicked();
    void onCancelClicked();
    void onSearchTextChanged(const QString &text);
    void onToggleShowPassword();

    // delete related slots
    void onDeleteClicked();            // initial trash press -> show inline confirmation
    void onConfirmDeleteClicked();     // user confirms delete inline
    void onCancelDeleteClicked();      // user cancels the inline deletion confirm

private:
    void setupUi();
    void applyStyle();
    bool inEditMode() const { return editing_; }
    void enterEditMode();
    void exitEditMode(bool saveChanges);
    void animateEditTransition(bool showEditors); // helper for fade animations

    ApplicationContext* ctx_{nullptr};
    DatabaseManager* db_{nullptr};
    EncryptionManager* enc_{nullptr};
    UserManager* uMgr_{nullptr};
    ItemManager* iMgr_{nullptr};

    enum ItemRoles {
        TitleRole    = Qt::UserRole + 1,
        UsernameRole = Qt::UserRole + 2,
        WebsiteRole  = Qt::UserRole + 3,
        PasswordRole = Qt::UserRole + 4,
        ItemIdRole = Qt::UserRole + 5
    };

    // UI pointers
    QListWidget *sidebarList_;
    QListWidget *middleList_;

    // Labels (view mode)
    QLabel *iconLabel_;
    QLabel *titleLabel_;
    QLabel *metaLabel_;
    QLabel *usernameLabel_;
    QLabel *passwordLabel_;
    QLabel *websiteLabel_;

    // Editors (edit mode)
    QLineEdit *titleEdit_;
    QLineEdit *usernameEdit_;
    QLineEdit *passwordEdit_;
    QLineEdit *websiteEdit_;

    // Header controls
    QLineEdit *searchBar_;
    QPushButton *addNewBtn_;

    // Detail controls
    QPushButton *editBtn_;
    QPushButton *saveBtn_;
    QPushButton *cancelBtn_;
    QPushButton *showPassBtn_;
    QPushButton *deleteBtn_;

    // Inline delete confirmation buttons (replace Save/Cancel during confirm)
    QPushButton *confirmDeleteBtn_;
    QPushButton *cancelDeleteBtn_;

    bool editing_;
    bool passwordRevealed_; // view-mode: whether the password label is showing plaintext
};

#endif // MAINWINDOW_H
