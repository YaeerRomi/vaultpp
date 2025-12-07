#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "passwordanalyzer.h"

class QFrame;
class QListWidget;
class QLabel;
class QLineEdit;
class QPushButton;
class QSlider;
class QCheckBox;
class QWidget;
class QProgressBar;

class ApplicationContext;
class VaultController;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr, ApplicationContext* ctx = nullptr, VaultController* controller = nullptr);

    //Programmatic API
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
    void onGeneratePasswordClicked();
    void onGeneratorCategoryToggled(bool checked);
    void onGeneratorLengthChanged(int value);
    void onCloseGeneratorClicked();
    void updatePasswordStrength(const QString &password);
    void onPasswordEditTextChanged(const QString &text);

    // delete related slots
    void onDeleteClicked();
    void onConfirmDeleteClicked();
    void onCancelDeleteClicked();

    void onSidebarSelectionChanged(int row);
    void onChangeMasterPasswordClicked();

private:
    void setupUi();
    void applyStyle();
    bool inEditMode() const { return editing_; }
    void enterEditMode();
    void exitEditMode(bool saveChanges);
    void animateEditTransition(bool showEditors);

    ApplicationContext* ctx_{nullptr};
    VaultController* controller_{nullptr};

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

    // Labels
    QLabel *iconLabel_;
    QLabel *titleLabel_;
    QLabel *metaLabel_;
    QLabel *usernameLabel_;
    QLabel *passwordLabel_;
    QLabel *websiteLabel_;

    // Editors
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

    // Delete confirmation buttons
    QPushButton *confirmDeleteBtn_;
    QPushButton *cancelDeleteBtn_;

    // Password generator UI
    QFrame   *generatorFrame_ = nullptr;
    QPushButton *generatePasswordBtn_ = nullptr;
    QPushButton *closeGeneratorBtn_ = nullptr;

    QSlider *passwordLengthSlider_ = nullptr;
    QLabel *passwordLengthValueLabel_ = nullptr;
    QCheckBox *lowercaseCheckBox_ = nullptr;
    QCheckBox *uppercaseCheckBox_ = nullptr;
    QCheckBox *digitsCheckBox_ = nullptr;
    QCheckBox *symbolsCheckBox_ = nullptr;

    QWidget *passwordStrengthRow_ = nullptr;
    QLabel *passwordStrengthLabel_ = nullptr;
    QProgressBar *passwordStrengthBar_ = nullptr;

    // Middle heading so we can change text from "ALL ITEMS" to "PROFILE"
    QLabel *headingLabel_ = nullptr;

    // Detail frames so we can hide/show them
    QFrame *usernameFrame_ = nullptr;
    QFrame *passwordFrame_ = nullptr;
    QFrame *websiteFrame_  = nullptr;
    QFrame *settingsFrame_ = nullptr;  // new settings card (details pane)

    // Settings widgets
    QLineEdit   *currentMasterEdit_  = nullptr;
    QLineEdit   *newMasterEdit_      = nullptr;
    QLineEdit   *confirmMasterEdit_  = nullptr;
    QPushButton *applyMasterPassBtn_ = nullptr;

    PasswordAnalyzer analyzer_;

    bool editing_;
    bool passwordRevealed_;
};

#endif // MAINWINDOW_H
