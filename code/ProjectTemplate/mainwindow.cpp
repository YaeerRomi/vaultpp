#include "mainwindow.h"

#include "applicationcontext.h"
#include "item.h"
#include "vaultcontroller.h"
#include "passwordgenerator.h"
#include "logindialog.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QListWidget>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QIcon>
#include <QFrame>
#include <QSpacerItem>
#include <QGroupBox>
#include <QFont>
#include <QListWidgetItem>
#include <QApplication>
#include <QMessageBox>

#include <QSpinBox>
#include <QCheckBox>
#include <QGroupBox>
#include <QGridLayout>
#include <QProgressBar>
#include <QStackedWidget>

#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>
#include <QParallelAnimationGroup>
#include <QDebug>
#include <vector>
#include <iterator>
#include <exception>

MainWindow::MainWindow(QWidget *parent, ApplicationContext* ctx, VaultController* controller)
    : QMainWindow(parent), ctx_(ctx), controller_(controller),
    sidebarList_(nullptr), middleList_(nullptr),
    iconLabel_(nullptr), titleLabel_(nullptr), metaLabel_(nullptr),
    usernameLabel_(nullptr), passwordLabel_(nullptr), websiteLabel_(nullptr),
    titleEdit_(nullptr), usernameEdit_(nullptr), passwordEdit_(nullptr), websiteEdit_(nullptr),
    searchBar_(nullptr), addNewBtn_(nullptr),
    editBtn_(nullptr), saveBtn_(nullptr), cancelBtn_(nullptr), showPassBtn_(nullptr), deleteBtn_(nullptr),
    confirmDeleteBtn_(nullptr), cancelDeleteBtn_(nullptr),
    editing_(false),
    passwordRevealed_(false), headingLabel_(nullptr),
    middleStack_(nullptr), itemsListPage_(nullptr), profileListPage_(nullptr),
    profileUsernameValue_(nullptr), profileMasterValue_(nullptr),
    profileChangeMasterBtn_(nullptr), profileSettingsBtn_(nullptr), profileLogoutBtn_(nullptr),
    usernameFrame_(nullptr), passwordFrame_(nullptr), websiteFrame_(nullptr),
    currentMasterEdit_(nullptr), newMasterEdit_(nullptr),
    confirmMasterEdit_(nullptr), applyMasterPassBtn_(nullptr),
    detailsStack_(nullptr), itemsPage_(nullptr), profilePage_(nullptr),
    itemDetailsStack_(nullptr), itemDetailsPage_(nullptr), itemDetailsEmptyPage_(nullptr),
    profileDetailsHeading_(nullptr), profileDetailsStack_(nullptr),
    profileDetailsEmptyPage_(nullptr),
    changeMasterFrame_(nullptr), profileSettingsFrame_(nullptr),
    lockoutDurationSpin_(nullptr), applySettingsBtn_(nullptr)
{
    setFixedSize(1220,680);
    setupUi();
    applyStyle();

    if (auto optUser = ctx_->getCurrentUser()) {
        const auto &items = optUser->getItems();

        for (const auto &item : items) {
            addEntry(QString::fromStdString(item.getTitle()),
                     QString::fromStdString(item.getUsername()),
                     QString::fromStdString(item.getURL()),
                     QString::fromStdString(item.getPassword()),
                     item.getId());
        }
    }

    refreshProfileInfo();

    if (itemDetailsStack_ && itemDetailsEmptyPage_) {
        itemDetailsStack_->setCurrentWidget(itemDetailsEmptyPage_);
    }
}

void MainWindow::addEntry(const QString &title,
                          const QString &username,
                          const QString &website,
                          const QString &password,
                          int itemId)
{
    QListWidgetItem *it = new QListWidgetItem(title);
    it->setData(TitleRole, title);
    it->setData(UsernameRole, username);
    it->setData(WebsiteRole, website);
    it->setData(PasswordRole, password);
    it->setData(ItemIdRole, itemId);
    middleList_->addItem(it);
}

void MainWindow::selectEntry(int index)
{
    if (index >= 0 && index < middleList_->count()) middleList_->setCurrentRow(index);
}

void MainWindow::onEntrySelected()
{
    qDebug() << "MainWindow::onEntrySelected invoked";
    passwordRevealed_ = false;
    if (showPassBtn_) {
        showPassBtn_->setIcon(QIcon(":/icons/show_btn.svg"));
        showPassBtn_->setToolTip("Show password");
    }

    QListWidgetItem *it = middleList_->currentItem();
    if (!it) {
        // no selection -> show empty placeholder
        if (itemDetailsStack_ && itemDetailsEmptyPage_) {
            itemDetailsStack_->setCurrentWidget(itemDetailsEmptyPage_);
        }
        titleLabel_->setText("Select an item");
        usernameLabel_->setText("<no username>");
        passwordLabel_->setText("<no password>");
        websiteLabel_->setText("<no website>");
        iconLabel_->setText("—");
        editBtn_->setEnabled(false);
        // keep showPassBtn visible but disabled when no item
        showPassBtn_->setEnabled(false);
        deleteBtn_->setVisible(false);
        confirmDeleteBtn_->setVisible(false);
        cancelDeleteBtn_->setVisible(false);
        qDebug() << "MainWindow::onEntrySelected - no item selected";
        return;
    }

    showPassBtn_->setEnabled(true);

    QString title    = it->data(TitleRole).toString();
    QString username = it->data(UsernameRole).toString();
    QString website  = it->data(WebsiteRole).toString();
    QString password = it->data(PasswordRole).toString();

    if (title.isEmpty()) title = it->text();
    if (username.isEmpty()) username = QStringLiteral("<username>");
    if (password.isEmpty()) password = QStringLiteral("<password>");

    titleLabel_->setText(title);
    usernameLabel_->setText(username);
    // show masked in view by default (unless passwordRevealed_ true)
    passwordLabel_->setText(QString::fromUtf8("••••••••••"));
    websiteLabel_->setText(website);
    // header subtitle shows website if present
    if (!website.isEmpty()) {
        metaLabel_->setText(website);
        metaLabel_->setVisible(true);
    } else {
        metaLabel_->clear();
        metaLabel_->setVisible(false);
    }

    // ensure details page is visible now that we have a selection
    if (itemDetailsStack_ && itemDetailsPage_) {
        itemDetailsStack_->setCurrentWidget(itemDetailsPage_);
    }

    // If we're in edit mode while selection changed, cancel editing
    if (editing_) exitEditMode(false);

    editBtn_->setEnabled(true);
    deleteBtn_->setVisible(false);
    confirmDeleteBtn_->setVisible(false);
    cancelDeleteBtn_->setVisible(false);
    qDebug() << "MainWindow::onEntrySelected completed for title" << title;
}

void MainWindow::onNewItemClicked()
{
    // create a placeholder only in-memory during edit; remove if cancelled
    addEntry("", "", "", "");
    int newRow = middleList_->count() - 1;
    selectEntry(newRow);
    if (itemDetailsStack_ && itemDetailsPage_) {
        itemDetailsStack_->setCurrentWidget(itemDetailsPage_);
    }
    enterEditMode();
    // mark the placeholder so we can remove it if cancel happens
    QListWidgetItem *it = middleList_->item(newRow);
    if (it) {
        it->setText("(new item)");
        it->setData(Qt::UserRole, QVariant(QStringLiteral("placeholder")));
    }
}

void MainWindow::onEditClicked()
{
    enterEditMode();
}

void MainWindow::onSaveClicked()
{
    exitEditMode(true);
}

void MainWindow::onCancelClicked()
{
    exitEditMode(false);
}

void MainWindow::onToggleShowPassword()
{
    QListWidgetItem *it = middleList_->currentItem();
    if (!it) return;

    auto setToggleIcon = [this](bool hide) {
        if (!showPassBtn_) return;
        showPassBtn_->setIcon(QIcon(hide ? ":/icons/hide_btn.svg" : ":/icons/show_btn.svg"));
        showPassBtn_->setToolTip(hide ? "Hide password" : "Show password");
    };

    if (editing_) {
        // editing: toggle passwordEdit echo mode
        if (!passwordEdit_) return;

        if (passwordEdit_->echoMode() == QLineEdit::Password) {
            // switching to visible
            passwordEdit_->setEchoMode(QLineEdit::Normal);
            setToggleIcon(true);

            // show strength for the current edited password
            updatePasswordStrength(passwordEdit_->text());
        } else {
            // switching back to masked
            passwordEdit_->setEchoMode(QLineEdit::Password);
            setToggleIcon(false);

            // hide the strength bar
            updatePasswordStrength(QString()); // empty -> hides row
        }
    } else {
        // view mode: toggle label between masked and plaintext (not editable)
        QString password = it->data(PasswordRole).toString();
        if (password.isEmpty()) password = QStringLiteral("<password>");

        passwordRevealed_ = !passwordRevealed_;
        if (passwordRevealed_) {
            passwordLabel_->setText(password);
            setToggleIcon(true);

            // show strength for the stored password
            updatePasswordStrength(password);
        } else {
            passwordLabel_->setText(QString::fromUtf8("••••••••••"));
            setToggleIcon(false);

            // hide the strength bar again
            updatePasswordStrength(QString()); // empty -> hides row
        }
    }
}

void MainWindow::onGeneratePasswordClicked()
{
    // Only makes sense in edit mode
    if (!editing_) {
        return;
    }

    // 1st click: show the options panel, but do NOT generate yet
    if (generatorFrame_ && !generatorFrame_->isVisible()) {
        generatorFrame_->setVisible(true);
        // Optionally change button text to indicate the next step:
        // generatePasswordBtn_->setText("Generate now");
        return;
    }

    // 2nd (and subsequent) clicks: generate using current options

    // Build options from checkboxes
    PasswordGenerator::Options opts;
    opts.useLowercase = lowercaseCheckBox_ && lowercaseCheckBox_->isChecked();
    opts.useUppercase = uppercaseCheckBox_ && uppercaseCheckBox_->isChecked();
    opts.useDigits    = digitsCheckBox_    && digitsCheckBox_->isChecked();
    opts.useSymbols   = symbolsCheckBox_   && symbolsCheckBox_->isChecked();
    opts.minLength    = 4;
    opts.maxLength    = 64;

    int requestedLength = passwordLengthSlider_
                              ? passwordLengthSlider_->value()
                              : 16;

    PasswordGenerator generator(opts);
    std::string generated = generator.generate(requestedLength);
    QString pwd = QString::fromStdString(generated);

    // Put it into the edit field; your save logic / controller
    // will persist it when the user clicks Save.
    passwordEdit_->setText(pwd);

    // If the password is currently revealed in view, sync the label, too
    if (passwordRevealed_) {
        passwordLabel_->setText(pwd);
    }
}

void MainWindow::onGeneratorCategoryToggled(bool checked)
{
    Q_UNUSED(checked);

    // Figure out which checkbox sent the signal
    QCheckBox *senderBox = qobject_cast<QCheckBox*>(sender());
    if (!senderBox) {
        return;
    }

    // Count how many categories are currently enabled
    int checkedCount = 0;
    if (lowercaseCheckBox_ && lowercaseCheckBox_->isChecked()) ++checkedCount;
    if (uppercaseCheckBox_ && uppercaseCheckBox_->isChecked()) ++checkedCount;
    if (digitsCheckBox_    && digitsCheckBox_->isChecked())    ++checkedCount;
    if (symbolsCheckBox_   && symbolsCheckBox_->isChecked())   ++checkedCount;

    // If this toggle would result in 0 checked boxes,
    // immediately re-enable the one the user tried to uncheck.
    if (checkedCount == 0) {
        senderBox->blockSignals(true);
        senderBox->setChecked(true);
        senderBox->blockSignals(false);
    }
}

void MainWindow::onGeneratorLengthChanged(int value)
{
    if (passwordLengthValueLabel_) {
        passwordLengthValueLabel_->setText(QString::number(value));
    }
}

void MainWindow::onCloseGeneratorClicked()
{
    if (generatorFrame_) {
        generatorFrame_->setVisible(false);
    }
}

void MainWindow::updatePasswordStrength(const QString &password)
{
    if (!passwordStrengthRow_ || !passwordStrengthBar_ || !passwordStrengthLabel_) {
        return;
    }

    // If there's no real password, keep the row visible but neutral so layout doesn't jump
    if (password.isEmpty() || password == QStringLiteral("<password>")) {
        passwordStrengthBar_->setValue(0);
        passwordStrengthLabel_->setText("Strength: –");
        passwordStrengthBar_->setStyleSheet(QString());
        passwordStrengthRow_->setVisible(true);
        return;
    }

    // Analyze with your PasswordAnalyzer
    PasswordAnalyzer::Category cat = analyzer_.analyze(password.toStdString());

    // Map category -> bar value (0–100)
    int barValue = 0;
    QString color;

    switch (cat) {
    case PasswordAnalyzer::Category::VeryWeak:
        barValue = 15;
        color = "#ef4444";   // red
        break;
    case PasswordAnalyzer::Category::Weak:
        barValue = 35;
        color = "#f97316";   // orange
        break;
    case PasswordAnalyzer::Category::Fair:
        barValue = 50;
        color = "#facc15";   // yellow
        break;
    case PasswordAnalyzer::Category::FairlyStrong:
        barValue = 70;
        color = "#bef264";   // yellow-green / lime
        break;
    case PasswordAnalyzer::Category::Strong:
        barValue = 85;
        color = "#a3e635";   // strong yellow-green
        break;
    case PasswordAnalyzer::Category::VeryStrong:
        barValue = 100;
        color = "#10b981";   // green (save button color)
        break;
    case PasswordAnalyzer::Category::None:
    default:
        barValue = 0;
        color = "#4b5563";   // neutral gray
        break;
    }

    passwordStrengthBar_->setValue(barValue);

    // Apply color-specific style for the chunk
    QString barStyle = QStringLiteral(
                           "QProgressBar { "
                           "  background: #111827; "
                           "  border-radius: 4px; "
                           "  border: 1px solid #374151; "
                           "} "
                           "QProgressBar::chunk { "
                           "  background-color: %1; "
                           "  border-radius: 4px; "
                           "}"
                           ).arg(color);

    passwordStrengthBar_->setStyleSheet(barStyle);

    // Label text
    std::string catStr = PasswordAnalyzer::categoryToString(cat);
    passwordStrengthLabel_->setText(
        QStringLiteral("Strength: %1").arg(QString::fromStdString(catStr))
        );

    passwordStrengthRow_->setVisible(true);
}

void MainWindow::onPasswordEditTextChanged(const QString &text)
{
    // Only care in edit mode
    if (!editing_) {
        return;
    }

    // If the password is currently shown (echoMode Normal),
    // keep the strength bar in sync with whatever the user types.
    if (passwordEdit_->echoMode() == QLineEdit::Normal) {
        updatePasswordStrength(text);
    } else {
        // If user has it hidden, hide the bar as well
        updatePasswordStrength(QString()); // empty -> hides row
    }
}

void MainWindow::showProfileDetailsPage(QWidget *page, const QString &heading)
{
    if (profileDetailsStack_ && page) {
        profileDetailsStack_->setCurrentWidget(page);
    }
    if (profileDetailsHeading_) {
        profileDetailsHeading_->setText(heading);
    }
}

void MainWindow::refreshProfileInfo()
{
    QString username = QStringLiteral("<user>");
    if (ctx_ && ctx_->getCurrentUser() && !ctx_->getCurrentUser()->getUsername().empty()) {
        username = QString::fromStdString(ctx_->getCurrentUser()->getUsername());
    }

    if (profileUsernameValue_) {
        profileUsernameValue_->setText(username);
    }
    if (searchBar_) {
        searchBar_->setPlaceholderText("Search in " + username);
    }
    if (profileMasterValue_) {
        profileMasterValue_->setText("******");
    }
    if (lockoutDurationSpin_ && ctx_) {
        lockoutDurationSpin_->setValue(ctx_->getLockoutSeconds());
    }
}

// --- New inline delete flow ---
// User clicks trash button while editing -> show inline confirm Delete + Cancel
void MainWindow::onDeleteClicked()
{
    if (!editing_) return;

    // hide Save/Cancel/Trash, show inline confirmDelete + cancelDelete
    saveBtn_->setVisible(false);
    cancelBtn_->setVisible(false);
    deleteBtn_->setVisible(false);

    confirmDeleteBtn_->setVisible(true);
    cancelDeleteBtn_->setVisible(true);

    // focus cancelDelete so users can cancel quickly
    cancelDeleteBtn_->setFocus();
}

// User confirms deletion inline
void MainWindow::onConfirmDeleteClicked()
{
    QListWidgetItem *it = middleList_->currentItem();
    if (!it) return;

    int idx = middleList_->row(it);

    QVariant v = it->data(ItemIdRole);
    bool ok = false;
    int id = v.toInt(&ok);
    if (!ok) id = -1;

    QString title    = it->data(TitleRole).toString();
    QString username = it->data(UsernameRole).toString();
    QString website  = it->data(WebsiteRole).toString();
    QString password = it->data(PasswordRole).toString();

    delete middleList_->takeItem(idx);

    Item item;
    item.setTitle(title.toStdString());
    item.setUsername(username.toStdString());
    item.setURL(website.toStdString());
    item.setPassword(password.toStdString());

    if (!controller_) {
        QMessageBox::critical(this, "Internal Error", "No data controller available.");
        return;
    }

    item.setId(id);
    controller_->deleteItem(item);

    // restore UI
    confirmDeleteBtn_->setVisible(false);
    cancelDeleteBtn_->setVisible(false);
    saveBtn_->setVisible(false);
    cancelBtn_->setVisible(false);
    deleteBtn_->setVisible(false);
    editBtn_->setVisible(true);
    editing_ = false;

    // select next reasonable item
    if (middleList_->count() > 0) {
        int newIndex = qBound(0, idx, middleList_->count() - 1);
        middleList_->setCurrentRow(newIndex);
    } else {
        // nothing left -> clear details
        titleLabel_->setText("Select an item");
        usernameLabel_->setText("<no username>");
        passwordLabel_->setText("<no password>");
        websiteLabel_->setText("<no website>");
        showPassBtn_->setEnabled(false);
        if (itemDetailsStack_ && itemDetailsEmptyPage_) {
            itemDetailsStack_->setCurrentWidget(itemDetailsEmptyPage_);
        }
    }
}

// User cancels the inline deletion -> restore Save/Cancel/Trash
void MainWindow::onCancelDeleteClicked()
{
    // hide confirm buttons
    confirmDeleteBtn_->setVisible(false);
    cancelDeleteBtn_->setVisible(false);

    // show original buttons (we stay in edit mode)
    saveBtn_->setVisible(true);
    cancelBtn_->setVisible(true);
    deleteBtn_->setVisible(true);
    // focus back to save button for keyboard flow
    saveBtn_->setFocus();
}
// --- end delete flow ---

void MainWindow::enterEditMode()
{
    if (editing_) return;
    QListWidgetItem *it = middleList_->currentItem();
    if (!it) return;

    editing_ = true;

    // populate editors with current values
    QString title    = it->data(TitleRole).toString();
    QString username = it->data(UsernameRole).toString();
    QString website  = it->data(WebsiteRole).toString();
    QString password = it->data(PasswordRole).toString();

    titleEdit_->setText(title.isEmpty() ? it->text() : title);
    titleEdit_->setText(title);
    usernameEdit_->setText(username);
    websiteEdit_->setText(website);
    passwordEdit_->setText(password);

    // ensure password edit starts masked
    passwordEdit_->setEchoMode(QLineEdit::Password);
    showPassBtn_->setIcon(QIcon(":/icons/show_btn.svg"));
    showPassBtn_->setToolTip("Show password");

    // make editors visible and animate!
    animateEditTransition(true);

    // swap buttons: hide edit, show save/cancel and delete
    editBtn_->setVisible(false);
    saveBtn_->setVisible(true);
    cancelBtn_->setVisible(true);
    deleteBtn_->setVisible(true);

    // ensure confirm-delete buttons hidden initially
    confirmDeleteBtn_->setVisible(false);
    cancelDeleteBtn_->setVisible(false);

    // show password toggle (now used to toggle edit echo mode)
    showPassBtn_->setVisible(true);

    generatePasswordBtn_->setVisible(true);
    generatorFrame_->setVisible(false); // keep controls hidden until button pressed

    titleEdit_->setFocus();
    titleEdit_->selectAll();
}

void MainWindow::exitEditMode(bool saveChanges)
{
    if (!editing_) return;

    QListWidgetItem *it = middleList_->currentItem();
    if (!it) {
        editing_ = false;
        return;
    }

    if (saveChanges) {
        // read editors into unique local names
        const QString newTitle    = titleEdit_->text().trimmed();
        if (newTitle.isEmpty()) {
            QMessageBox::warning(this, "Invalid title", "Title cannot be empty.");
            titleEdit_->setFocus();
            return; // keep editing
        }
        const QString newUsername = usernameEdit_->text();
        const QString newWebsite  = websiteEdit_->text();
        const QString newPassword = passwordEdit_->text();

        qDebug() << "MainWindow::exitEditMode save requested"
                 << "title:" << newTitle
                 << "username:" << newUsername
                 << "website:" << newWebsite
                 << "password length:" << newPassword.size();

        // build Item (plaintext)
        Item item;
        item.setTitle(newTitle.toStdString());
        item.setUsername(newUsername.toStdString());
        item.setURL(newWebsite.toStdString());
        item.setPassword(newPassword.toStdString());

        // read item id from the widget (if present)
        QVariant v = it->data(ItemIdRole);
        bool ok = false;
        int id = v.toInt(&ok);
        if (!ok) id = -1;

        try {
            if (!controller_) {
                QMessageBox::critical(this, "Internal Error", "No data controller available.");
                return;
            }
            if (id > 0) {
                qDebug() << "MainWindow::exitEditMode updating existing item id" << id;
                // existing -> update
                item.setId(id);
                if (!controller_->updateItem(item)) {
                    QMessageBox::warning(this, "Save failed", "Failed to update item in database.");
                    return; // keep editing
                }
                qDebug() << "MainWindow::exitEditMode update succeeded for id" << id;
            } else {
                qDebug() << "MainWindow::exitEditMode creating new item";
                // new -> add (addItem now returns created id)
                const int newId = controller_->createItem(item);
                qDebug() << "MainWindow::exitEditMode addItem returned" << newId;
                if (newId <= 0) {
                    QMessageBox::warning(this, "Save failed", "Failed to add new item to database.");
                    return; // keep editing
                }
                it->setData(ItemIdRole, newId);
            }
        } catch (const std::exception &ex) {
            qWarning() << "MainWindow::exitEditMode caught exception during save:" << ex.what();
            QMessageBox::critical(this, "Save failed", QStringLiteral("Unexpected error while saving: %1").arg(ex.what()));
            return;
        } catch (...) {
            qWarning() << "MainWindow::exitEditMode caught unknown exception during save";
            QMessageBox::critical(this, "Save failed", "Unexpected error while saving item.");
            return;
        }

        qDebug() << "MainWindow::exitEditMode updating QListWidget item with new data";
        // update the QListWidgetItem fields so onEntrySelected()/onEntrySelected-like logic reads the latest data
        it->setText(newTitle);
        it->setData(TitleRole, newTitle);
        it->setData(UsernameRole, newUsername);
        it->setData(WebsiteRole, newWebsite);
        it->setData(PasswordRole, newPassword);
        it->setData(Qt::UserRole, QVariant()); // clear placeholder flag
    } else {
        // if this was a placeholder new item, remove it from UI since user cancelled
        if (it && it->data(Qt::UserRole).toString() == QStringLiteral("placeholder")) {
            int row = middleList_->row(it);
            delete middleList_->takeItem(row);
            it = nullptr;
        }
    } // end if (saveChanges)

    editing_ = false;
    qDebug() << "MainWindow::exitEditMode calling onEntrySelected";
    onEntrySelected();

    // animate back to view mode
    qDebug() << "MainWindow::exitEditMode calling animateEditTransition(false)";
    animateEditTransition(false);

    // swap buttons back
    saveBtn_->setVisible(false);
    cancelBtn_->setVisible(false);
    deleteBtn_->setVisible(false);
    editBtn_->setVisible(true);

    generatePasswordBtn_->setVisible(false);
    generatorFrame_->setVisible(false);
    passwordStrengthRow_->setVisible(false);

    // showPassBtn remains visible in view mode
    showPassBtn_->setVisible(true);
    qDebug() << "MainWindow::exitEditMode finished";
}

void MainWindow::onSidebarSelectionChanged(int row)
{
    // sidebarList_ items: {"Profile", "All Items"}
    const bool profileMode = (row == 0);

    // If the user switches away while editing an item, drop back to view mode
    // so the UI doesn't keep orphaned editors around.
    if (profileMode && editing_) {
        exitEditMode(false);
    }

    refreshProfileInfo();

    // Heading text in the middle column
    if (headingLabel_) {
        headingLabel_->setText(profileMode ? "PROFILE" : "ALL ITEMS");
    }

    // Middle list / search / add new: only useful for All Items
    if (middleStack_ && itemsListPage_ && profileListPage_) {
        middleStack_->setCurrentWidget(profileMode ? profileListPage_ : itemsListPage_);
    }
    if (addNewBtn_)   addNewBtn_->setVisible(!profileMode);
    if (searchBar_)   searchBar_->setVisible(!profileMode);

    // Swap the right pane between items and profile pages
    if (detailsStack_) {
        if (profileMode && profilePage_) {
            detailsStack_->setCurrentWidget(profilePage_);
            showProfileDetailsPage(profileDetailsEmptyPage_, "");
        } else if (!profileMode && itemsPage_) {
            detailsStack_->setCurrentWidget(itemsPage_);
        }
    }

    // When returning to All Items, refresh the details view
    if (!profileMode && middleList_ && middleList_->currentItem()) {
        onEntrySelected();
    } else if (!profileMode && itemDetailsStack_ && itemDetailsEmptyPage_) {
        itemDetailsStack_->setCurrentWidget(itemDetailsEmptyPage_);
    }
}

void MainWindow::onProfileChangeMasterClicked()
{
    showProfileDetailsPage(changeMasterFrame_, "Change Master Password");
    if (currentMasterEdit_)  currentMasterEdit_->clear();
    if (newMasterEdit_)      newMasterEdit_->clear();
    if (confirmMasterEdit_)  confirmMasterEdit_->clear();
}

void MainWindow::onProfileSettingsClicked()
{
    if (lockoutDurationSpin_ && ctx_) {
        lockoutDurationSpin_->setValue(ctx_->getLockoutSeconds());
    }
    showProfileDetailsPage(profileSettingsFrame_, "Settings");
}

void MainWindow::onApplySettingsClicked()
{
    if (!controller_ || !lockoutDurationSpin_) {
        return;
    }

    const int seconds = lockoutDurationSpin_->value();

    if (!controller_->changeCurrentUserLockoutSeconds(seconds)) {
        QMessageBox::warning(this,
                             "Error",
                             "Failed to update lockout duration in the database.");
        return;
    }

    QMessageBox::information(this,
                             "Settings saved",
                             "Lockout duration updated.");
    showProfileDetailsPage(profileDetailsEmptyPage_, "");
}

void MainWindow::onLogoutClicked()
{
    if (controller_) {
        controller_->logout();
    }

    middleList_->clear();
    if (itemDetailsStack_ && itemDetailsEmptyPage_) {
        itemDetailsStack_->setCurrentWidget(itemDetailsEmptyPage_);
    }
    onEntrySelected();
    refreshProfileInfo();

    hide();
    LoginDialog login(this, ctx_, controller_);
    const int result = login.exec();
    if (result == QDialog::Accepted && ctx_ && ctx_->getCurrentUser()) {
        // reload items for the new user
        if (auto optUser = ctx_->getCurrentUser()) {
            middleList_->clear();
            for (const auto &item : optUser->getItems()) {
                addEntry(QString::fromStdString(item.getTitle()),
                         QString::fromStdString(item.getUsername()),
                         QString::fromStdString(item.getURL()),
                         QString::fromStdString(item.getPassword()),
                         item.getId());
            }
        }
        refreshProfileInfo();
        if (middleList_->count() > 0) {
            middleList_->setCurrentRow(0);
            onEntrySelected();
        }
        if (sidebarList_) sidebarList_->setCurrentRow(1); // All Items
        if (detailsStack_ && itemsPage_) detailsStack_->setCurrentWidget(itemsPage_);
        if (middleStack_ && itemsListPage_) middleStack_->setCurrentWidget(itemsListPage_);
        show();
    } else {
        close();
    }
}

void MainWindow::onChangeMasterPasswordClicked()
{
    if (!controller_) {
        QMessageBox::critical(this, "Error",
                              "No controller available to change the master password.");
        return;
    }

    const QString currentPw = currentMasterEdit_ ? currentMasterEdit_->text() : QString();
    const QString newPw     = newMasterEdit_     ? newMasterEdit_->text()     : QString();
    const QString confirmPw = confirmMasterEdit_ ? confirmMasterEdit_->text() : QString();

    if (currentPw.isEmpty() || newPw.isEmpty() || confirmPw.isEmpty()) {
        QMessageBox::warning(this, "Missing fields",
                             "Please fill in all three password fields.");
        return;
    }

    if (newPw != confirmPw) {
        QMessageBox::warning(this, "Mismatch",
                             "New master password and confirmation do not match.");
        return;
    }

    if (newPw.size() < 2) {
        QMessageBox::warning(this, "Too short",
                             "New master password should be at least 8 characters long.");
        return;
    }

    bool ok = controller_->changeMasterPassword(
        currentPw.toStdString(),
        newPw.toStdString()
        );

    if (!ok) {
        QMessageBox::warning(this, "Change failed",
                             "Current master password is incorrect or the update failed.");
        return;
    }

    QMessageBox::information(this, "Success",
                             "Master password updated successfully.");

    currentMasterEdit_->clear();
    newMasterEdit_->clear();
    confirmMasterEdit_->clear();
}


void MainWindow::animateEditTransition(bool showEditors) {
    struct Pair {
        QWidget *from;
        QWidget *to;
    };

    QVector<Pair> pairs = {
        { titleLabel_, titleEdit_ },
        { usernameLabel_, usernameEdit_ },
        { passwordLabel_, passwordEdit_ },
        { websiteLabel_, websiteEdit_ }
    };

    QParallelAnimationGroup *group = new QParallelAnimationGroup(this);
    const int duration = 180;

    for (const Pair &p : pairs) {
        if (!p.from || !p.to) continue;

        if (!p.from->graphicsEffect()) {
            QGraphicsOpacityEffect *eff = new QGraphicsOpacityEffect(p.from);
            p.from->setGraphicsEffect(eff);
            eff->setOpacity(1.0);
        }
        if (!p.to->graphicsEffect()) {
            QGraphicsOpacityEffect *eff2 = new QGraphicsOpacityEffect(p.to);
            p.to->setGraphicsEffect(eff2);
            eff2->setOpacity(0.0);
        }

        p.to->setVisible(true);

        QPropertyAnimation *animOut = new QPropertyAnimation(p.from->graphicsEffect(), "opacity", group);
        animOut->setDuration(duration);
        animOut->setStartValue(showEditors ? 1.0 : 0.0);
        animOut->setEndValue(showEditors ? 0.0 : 1.0);

        QPropertyAnimation *animIn = new QPropertyAnimation(p.to->graphicsEffect(), "opacity", group);
        animIn->setDuration(duration);
        animIn->setStartValue(showEditors ? 0.0 : 1.0);
        animIn->setEndValue(showEditors ? 1.0 : 0.0);

        group->addAnimation(animOut);
        group->addAnimation(animIn);
    }

    connect(group, &QParallelAnimationGroup::finished, this, [pairs, showEditors]() {
        for (const Pair &p : pairs) {
            if (!p.from || !p.to) continue;
            if (showEditors) {
                p.from->setVisible(false);
                if (p.from->graphicsEffect())
                    static_cast<QGraphicsOpacityEffect*>(p.from->graphicsEffect())->setOpacity(0.0);
                if (p.to->graphicsEffect())
                    static_cast<QGraphicsOpacityEffect*>(p.to->graphicsEffect())->setOpacity(1.0);
            } else {
                p.to->setVisible(false);
                p.from->setVisible(true);
                if (p.from->graphicsEffect())
                    static_cast<QGraphicsOpacityEffect*>(p.from->graphicsEffect())->setOpacity(1.0);
                if (p.to->graphicsEffect())
                    static_cast<QGraphicsOpacityEffect*>(p.to->graphicsEffect())->setOpacity(0.0);
            }
        }
    });

    group->start(QAbstractAnimation::DeleteWhenStopped);
}

void MainWindow::onSearchTextChanged(const QString &text)
{
    const QString query = text.trimmed().toLower();
    for (int i = 0; i < middleList_->count(); ++i) {
        QListWidgetItem *it = middleList_->item(i);
        QString title = it->data(TitleRole).toString();
        if (title.isEmpty()) title = it->text();
        bool match = title.toLower().contains(query);
        it->setHidden(!match);
    }
}

void MainWindow::setupUi()
{
    QString username = QStringLiteral("<user>");
    if (ctx_ && ctx_->getCurrentUser()) {
        username = QString::fromStdString(ctx_->getCurrentUser()->getUsername());
    }

    QWidget *central = new QWidget(this);
    setCentralWidget(central);

    QVBoxLayout *outer = new QVBoxLayout(central);
    outer->setContentsMargins(12,12,12,12);
    outer->setSpacing(10);

    // Header row (search + add new) spanning the whole top
    QWidget *header = new QWidget(central);
    header->setObjectName("header");
    QHBoxLayout *headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(0,0,0,0);
    headerLayout->setSpacing(8);

    searchBar_ = new QLineEdit(header);
    searchBar_->setPlaceholderText("Search in " + username);
    searchBar_->setObjectName("searchBar");
    headerLayout->addWidget(searchBar_, 1);

    addNewBtn_ = new QPushButton("+ New Item", header);
    addNewBtn_->setObjectName("headerNewBtn");
    headerLayout->addWidget(addNewBtn_);

    // Lock header height so hiding controls doesn't change overall layout height
    header->setFixedHeight(header->sizeHint().height());

    outer->addWidget(header);

    // main content (three columns)
    QHBoxLayout *rootLayout = new QHBoxLayout();
    rootLayout->setContentsMargins(0,0,0,0);
    rootLayout->setSpacing(10);
    outer->addLayout(rootLayout, 1);



    // ---------------- Left Sidebar ----------------
    QWidget *sidebar = new QWidget(central);
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(260);
    QVBoxLayout *sbLayout = new QVBoxLayout(sidebar);
    sbLayout->setContentsMargins(16,16,16,16);
    sbLayout->setSpacing(12);

    QString initials;
    for (const auto& w : username.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts))
        initials += w.left(1).toUpper();

    QLabel *avatar = new QLabel(sidebar);
    avatar->setFixedSize(44,44);
    avatar->setText(initials);
    avatar->setAlignment(Qt::AlignCenter);
    avatar->setObjectName("avatar");
    sbLayout->addWidget(avatar, 0, Qt::AlignLeft);

    QLabel *title = new QLabel(QString::fromStdString(ctx_->getCurrentUser()->getUsername()), sidebar);
    title->setObjectName("sidebarTitle");
    sbLayout->addWidget(title);

    sidebarList_ = new QListWidget(sidebar);
    sidebarList_->setObjectName("sidebarList");
    sidebarList_->setSpacing(4);
    sidebarList_->addItems({"Profile", "All Items"});
    sidebarList_->setCurrentRow(1);
    sbLayout->addWidget(sidebarList_);
    sbLayout->addStretch();
    QLabel *footer = new QLabel("© 2025", sidebar);
    footer->setObjectName("footerLabel");
    sbLayout->addWidget(footer, 0, Qt::AlignHCenter);

    rootLayout->addWidget(sidebar);

    // ---------------- Middle List ----------------
    QWidget *middle = new QWidget(central);
    middle->setObjectName("middle");
    middle->setMinimumWidth(360);
    QVBoxLayout *midLayout = new QVBoxLayout(middle);
    midLayout->setContentsMargins(10,10,10,10);
    midLayout->setSpacing(8);

    headingLabel_ = new QLabel("ALL ITEMS", middle);
    headingLabel_->setObjectName("sectionHeading");
    midLayout->addWidget(headingLabel_);

    middleStack_ = new QStackedWidget(middle);
    middleStack_->setObjectName("middleStack");

    // Items page (default)
    itemsListPage_ = new QWidget(middleStack_);
    QVBoxLayout *itemsListLayout = new QVBoxLayout(itemsListPage_);
    itemsListLayout->setContentsMargins(0,0,0,0);
    itemsListLayout->setSpacing(0);

    middleList_ = new QListWidget(itemsListPage_);
    middleList_->setObjectName("middleList");
    middleList_->setSpacing(6);
    middleList_->setSelectionMode(QAbstractItemView::SingleSelection);
    itemsListLayout->addWidget(middleList_, 1);
    middleStack_->addWidget(itemsListPage_);

    // Profile page (stacked list)
    profileListPage_ = new QWidget(middleStack_);
    QVBoxLayout *profileListLayout = new QVBoxLayout(profileListPage_);
    profileListLayout->setContentsMargins(0,0,0,0);
    profileListLayout->setSpacing(8);

    // Username card
    QFrame *usernameCard = new QFrame(profileListPage_);
    usernameCard->setObjectName("infoCard");
    QVBoxLayout *usernameCardLayout = new QVBoxLayout(usernameCard);
    usernameCardLayout->setSpacing(6);
    QLabel *usernameLabel = new QLabel("Username", usernameCard);
    usernameLabel->setObjectName("infoLabel");
    usernameCardLayout->addWidget(usernameLabel);
    profileUsernameValue_ = new QLabel("–", usernameCard);
    profileUsernameValue_->setObjectName("infoValue");
    usernameCardLayout->addWidget(profileUsernameValue_);
    profileListLayout->addWidget(usernameCard);

    // Master password card
    QFrame *masterCard = new QFrame(profileListPage_);
    masterCard->setObjectName("infoCard");
    QVBoxLayout *masterCardLayout = new QVBoxLayout(masterCard);
    masterCardLayout->setSpacing(6);
    QLabel *masterLabel = new QLabel("MasterPassword", masterCard);
    masterLabel->setObjectName("infoLabel");
    masterCardLayout->addWidget(masterLabel);
    profileMasterValue_ = new QLabel("******", masterCard);
    profileMasterValue_->setObjectName("infoValue");
    masterCardLayout->addWidget(profileMasterValue_);
    profileListLayout->addWidget(masterCard);

    // Action buttons (separate from cards)
    QWidget *profileButtons = new QWidget(profileListPage_);
    QVBoxLayout *btnLayout = new QVBoxLayout(profileButtons);
    btnLayout->setContentsMargins(0,0,0,0);
    btnLayout->setSpacing(8);

    profileChangeMasterBtn_ = new QPushButton("Change Master Password", profileButtons);
    profileChangeMasterBtn_->setObjectName("editBtn");
    profileChangeMasterBtn_->setMinimumHeight(36);
    btnLayout->addWidget(profileChangeMasterBtn_);

    profileSettingsBtn_ = new QPushButton("Settings", profileButtons);
    profileSettingsBtn_->setObjectName("editBtn");
    profileSettingsBtn_->setMinimumHeight(36);
    btnLayout->addWidget(profileSettingsBtn_);

    profileListLayout->addWidget(profileButtons);
    profileListLayout->addStretch();

    // Logout anchored at bottom
    profileLogoutBtn_ = new QPushButton("Logout", profileListPage_);
    profileLogoutBtn_->setObjectName("cancelBtn");
    profileLogoutBtn_->setMinimumHeight(36);
    profileListLayout->addWidget(profileLogoutBtn_);

    middleStack_->addWidget(profileListPage_);
    middleStack_->setCurrentWidget(itemsListPage_);

    midLayout->addWidget(middleStack_, 1);

    rootLayout->addWidget(middle);

    // ---------------- Right Details Pane ----------------
    QWidget *details = new QWidget(central);
    details->setObjectName("details");
    QVBoxLayout *detLayout = new QVBoxLayout(details);
    detLayout->setContentsMargins(18,18,18,18);
    detLayout->setSpacing(14);

    detailsStack_ = new QStackedWidget(details);
    detailsStack_->setObjectName("detailsStack");
    detLayout->addWidget(detailsStack_);

    // Page that shows vault items
    itemsPage_ = new QWidget(detailsStack_);
    QVBoxLayout *itemsLayout = new QVBoxLayout(itemsPage_);
    itemsLayout->setContentsMargins(0,0,0,0);
    itemsLayout->setSpacing(14);

    itemDetailsStack_ = new QStackedWidget(itemsPage_);
    itemDetailsStack_->setObjectName("itemDetailsStack");
    itemsLayout->addWidget(itemDetailsStack_, 1);

    itemDetailsEmptyPage_ = new QWidget(itemDetailsStack_);
    itemDetailsStack_->addWidget(itemDetailsEmptyPage_);

    itemDetailsPage_ = new QWidget(itemDetailsStack_);
    QVBoxLayout *itemDetailsLayout = new QVBoxLayout(itemDetailsPage_);
    itemDetailsLayout->setContentsMargins(0,0,0,0);
    itemDetailsLayout->setSpacing(14);

    QWidget *topRow = new QWidget(itemDetailsPage_);
    QHBoxLayout *topRowLayout = new QHBoxLayout(topRow);
    topRowLayout->setContentsMargins(0,0,0,0);
    topRowLayout->setSpacing(12);

    iconLabel_ = new QLabel(topRow);
    iconLabel_->setFixedSize(0,0); // hide icon per new UI
    iconLabel_->setVisible(false);
    iconLabel_->setAlignment(Qt::AlignCenter);
    iconLabel_->setObjectName("bigIcon");
    topRowLayout->addWidget(iconLabel_);

    // Title area: label + edit (stacked via visibility)
    QVBoxLayout *titleColumn = new QVBoxLayout();
    titleLabel_ = new QLabel("", topRow);
    titleLabel_->setObjectName("titleLabel");
    titleEdit_ = new QLineEdit(topRow);
    titleEdit_->setObjectName("titleEdit");
    titleEdit_->setVisible(false);
    titleEdit_->setPlaceholderText("title");
    titleColumn->addWidget(titleLabel_);
    titleColumn->addWidget(titleEdit_);
    metaLabel_ = new QLabel("", topRow);
    metaLabel_->setObjectName("metaLabel");
    metaLabel_->setVisible(false);
    titleColumn->addWidget(metaLabel_);
    topRowLayout->addLayout(titleColumn);

    topRowLayout->addStretch();

    // Edit / Save / Cancel / Delete buttons
    editBtn_ = new QPushButton("Edit", topRow);
    editBtn_->setObjectName("editBtn");
    editBtn_->setIcon(QIcon(":/icons/edit_btn.svg"));
    editBtn_->setIconSize(QSize(16,16));
    topRowLayout->addWidget(editBtn_);
    saveBtn_ = new QPushButton("Save", topRow);
    saveBtn_->setObjectName("saveBtn");
    saveBtn_->setVisible(false);
    saveBtn_->setIcon(QIcon(":/icons/save_btn.svg"));
    saveBtn_->setIconSize(QSize(16,16));
    topRowLayout->addWidget(saveBtn_);
    cancelBtn_ = new QPushButton("Cancel", topRow);
    cancelBtn_->setObjectName("cancelBtn");
    cancelBtn_->setVisible(false);
    topRowLayout->addWidget(cancelBtn_);

    deleteBtn_ = new QPushButton("", topRow);
    deleteBtn_->setObjectName("deleteBtn");
    deleteBtn_->setIcon(QIcon(":/icons/delete_btn.svg"));
    deleteBtn_->setIconSize(QSize(16,16));
    deleteBtn_->setVisible(false);
    deleteBtn_->setFixedSize(36, 28);
    deleteBtn_->setToolTip("Delete this entry");
    topRowLayout->addWidget(deleteBtn_);

    // Inline confirm/cancel delete buttons (hidden until trash clicked)
    confirmDeleteBtn_ = new QPushButton("Delete", topRow);
    confirmDeleteBtn_->setObjectName("confirmDeleteBtn");
    confirmDeleteBtn_->setVisible(false);
    confirmDeleteBtn_->setStyleSheet("background:#f44336;color:white;border-radius:8px;padding:6px 10px;");

    cancelDeleteBtn_ = new QPushButton("Cancel", topRow);
    cancelDeleteBtn_->setObjectName("cancelDeleteBtn");
    cancelDeleteBtn_->setVisible(false);

    topRowLayout->addWidget(confirmDeleteBtn_);
    topRowLayout->addWidget(cancelDeleteBtn_);

    itemDetailsLayout->addWidget(topRow);

    // username card: label + editor (shared height)
    usernameFrame_ = new QFrame(itemDetailsPage_);
    usernameFrame_->setObjectName("infoCard");
    QVBoxLayout *uLayout = new QVBoxLayout(usernameFrame_);
    uLayout->setSpacing(8);
    uLayout->setContentsMargins(8,8,8,8);

    QLabel *uLabel = new QLabel("username", usernameFrame_);
    uLabel->setObjectName("infoLabel");
    uLayout->addWidget(uLabel);

    QWidget *uContentRow = new QWidget(usernameFrame_);
    QHBoxLayout *uRowLayout = new QHBoxLayout(uContentRow);
    uRowLayout->setContentsMargins(0,0,0,0);
    uRowLayout->setSpacing(8);

    usernameLabel_ = new QLabel("<username>", uContentRow);
    usernameLabel_->setObjectName("infoValue");
    usernameLabel_->setMinimumHeight(28);
    usernameLabel_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    usernameEdit_ = new QLineEdit(uContentRow);
    usernameEdit_->setObjectName("usernameEdit");
    usernameEdit_->setVisible(false);
    usernameEdit_->setPlaceholderText("username");
    usernameEdit_->setMinimumHeight(28);
    usernameEdit_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    uRowLayout->addWidget(usernameLabel_, 1);
    uRowLayout->addWidget(usernameEdit_, 1);

    uLayout->addWidget(uContentRow);
    itemDetailsLayout->addWidget(usernameFrame_);

    // password card: label + editor + eye (shared height)
    passwordFrame_ = new QFrame(itemDetailsPage_);
    passwordFrame_->setObjectName("infoCard");
    QVBoxLayout *pwLayoutOuter = new QVBoxLayout(passwordFrame_);
    pwLayoutOuter->setSpacing(8);
    pwLayoutOuter->setContentsMargins(8,8,8,8);

    QLabel *pLabel = new QLabel("password", passwordFrame_);
    pLabel->setObjectName("infoLabel");
    pwLayoutOuter->addWidget(pLabel);

    QWidget *pwContentRow = new QWidget(passwordFrame_);
    QHBoxLayout *pwRowLayout = new QHBoxLayout(pwContentRow);
    pwRowLayout->setContentsMargins(0,0,0,0);
    pwRowLayout->setSpacing(8);

    passwordLabel_ = new QLabel(QString::fromUtf8("••••••••••"), pwContentRow);
    passwordLabel_->setObjectName("infoValue");
    passwordLabel_->setMinimumHeight(28);
    passwordLabel_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    passwordEdit_ = new QLineEdit(pwContentRow);
    passwordEdit_->setObjectName("passwordEdit");
    passwordEdit_->setEchoMode(QLineEdit::Password);
    passwordEdit_->setVisible(false);
    passwordEdit_->setPlaceholderText("password");
    passwordEdit_->setMinimumHeight(28);
    passwordEdit_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    showPassBtn_ = new QPushButton("", pwContentRow);
    showPassBtn_->setObjectName("showPassBtn");
    showPassBtn_->setVisible(true); // always visible
    showPassBtn_->setFixedSize(36, 28);
    showPassBtn_->setIcon(QIcon(":/icons/show_btn.svg"));
    showPassBtn_->setIconSize(QSize(16,16));
    showPassBtn_->setToolTip("Show password");

    pwRowLayout->addWidget(passwordLabel_, 1);
    pwRowLayout->addWidget(passwordEdit_, 1);
    pwRowLayout->addWidget(showPassBtn_);

    //Generate password button (only visible in edit mode)
    generatePasswordBtn_ = new QPushButton("Generate", pwContentRow);
    generatePasswordBtn_->setObjectName("generatePasswordBtn");
    generatePasswordBtn_->setFixedHeight(28);
    generatePasswordBtn_->setVisible(false); // hidden in view mode
    pwRowLayout->addWidget(generatePasswordBtn_);

    pwLayoutOuter->addWidget(pwContentRow);

    // --- Password strength row (hidden by default) ---
    passwordStrengthRow_ = new QWidget(passwordFrame_);
    QHBoxLayout *strengthLayout = new QHBoxLayout(passwordStrengthRow_);
    strengthLayout->setContentsMargins(0, 0, 0, 0);
    strengthLayout->setSpacing(4);

    passwordStrengthLabel_ = new QLabel("Strength: –", passwordStrengthRow_);
    passwordStrengthLabel_->setObjectName("infoLabel"); // reuse style
    strengthLayout->addWidget(passwordStrengthLabel_);

    passwordStrengthBar_ = new QProgressBar(passwordStrengthRow_);
    passwordStrengthBar_->setObjectName("passwordStrengthBar");
    passwordStrengthBar_->setRange(0, 100);
    passwordStrengthBar_->setValue(0);
    passwordStrengthBar_->setTextVisible(false);
    passwordStrengthBar_->setFixedHeight(10);          // thin bar
    strengthLayout->addWidget(passwordStrengthBar_);

    passwordStrengthRow_->setVisible(true);           // keep space allocated

    pwLayoutOuter->addWidget(passwordStrengthRow_);
    // --- end strength row ---

    itemDetailsLayout->addWidget(passwordFrame_);

    // --- Password generator controls (length + categories) ---
    generatorFrame_ = new QFrame(itemDetailsPage_);
    generatorFrame_->setObjectName("infoCard");
    generatorFrame_->setVisible(false); // hidden by default

    QVBoxLayout *genOuterLayout = new QVBoxLayout(generatorFrame_);
    genOuterLayout->setSpacing(8);
    genOuterLayout->setContentsMargins(8,8,8,8);

    // Top row: label + close button
    QWidget *genHeaderRow = new QWidget(generatorFrame_);
    QHBoxLayout *genHeaderLayout = new QHBoxLayout(genHeaderRow);
    genHeaderLayout->setContentsMargins(0,0,0,0);
    genHeaderLayout->setSpacing(6);

    QLabel *genLabel = new QLabel("password generator", genHeaderRow);
    genLabel->setObjectName("infoLabel");
    genHeaderLayout->addWidget(genLabel);

    genHeaderLayout->addStretch();

    closeGeneratorBtn_ = new QPushButton("×", genHeaderRow);
    closeGeneratorBtn_->setObjectName("closeGeneratorBtn");
    closeGeneratorBtn_->setFixedHeight(28);
    genHeaderLayout->addWidget(closeGeneratorBtn_);

    genOuterLayout->addWidget(genHeaderRow);

    // Content: length slider + value + horizontal checkbox row
    QWidget *genContentRow = new QWidget(generatorFrame_);
    QGridLayout *genGrid = new QGridLayout(genContentRow);
    genGrid->setContentsMargins(0,0,0,0);
    genGrid->setSpacing(6);

    // Length slider with value label
    QLabel *lengthLabel = new QLabel("Length:", genContentRow);
    lengthLabel->setObjectName("lengthLabel");
    passwordLengthSlider_ = new QSlider(Qt::Horizontal, genContentRow);
    passwordLengthSlider_->setRange(4, 64);
    passwordLengthSlider_->setValue(8);

    passwordLengthValueLabel_ = new QLabel("8", genContentRow);
    passwordLengthValueLabel_->setMinimumWidth(24);
    passwordLengthValueLabel_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    genGrid->addWidget(lengthLabel,               0, 0);
    genGrid->addWidget(passwordLengthSlider_,     0, 1);
    genGrid->addWidget(passwordLengthValueLabel_, 0, 2);

    // Checkboxes for character sets (horizontal row)
    lowercaseCheckBox_ = new QCheckBox("lower", genContentRow);
    uppercaseCheckBox_ = new QCheckBox("UPPER", genContentRow);
    digitsCheckBox_    = new QCheckBox("Digits", genContentRow);
    symbolsCheckBox_   = new QCheckBox("Symbols", genContentRow);

    lowercaseCheckBox_->setChecked(true);
    uppercaseCheckBox_->setChecked(true);
    digitsCheckBox_->setChecked(true);
    symbolsCheckBox_->setChecked(true);

    // Put all 4 checkboxes in a single horizontal row
    QWidget *checkRow = new QWidget(genContentRow);
    QHBoxLayout *checkLayout = new QHBoxLayout(checkRow);
    checkLayout->setContentsMargins(0,0,0,0);
    checkLayout->setSpacing(10);

    checkLayout->addWidget(lowercaseCheckBox_);
    checkLayout->addWidget(uppercaseCheckBox_);
    checkLayout->addWidget(digitsCheckBox_);
    checkLayout->addWidget(symbolsCheckBox_);
    checkLayout->addStretch();   // push them left, optional

    // Add that row as a single cell spanning all columns
    genGrid->addWidget(checkRow, 1, 0, 1, 3);

    genOuterLayout->addWidget(genContentRow);
    itemDetailsLayout->addWidget(generatorFrame_);
    // --- end password generator controls ---

    // website card: label + editor
    websiteFrame_ = new QFrame(itemDetailsPage_);
    websiteFrame_->setObjectName("infoCard");
    QVBoxLayout *wLayout = new QVBoxLayout(websiteFrame_);
    QLabel *wLabel = new QLabel("website", websiteFrame_);
    wLabel->setObjectName("infoLabel");
    wLayout->addWidget(wLabel);
    websiteLabel_ = new QLabel("<website>", websiteFrame_);
    websiteLabel_->setObjectName("infoValue");
    websiteEdit_ = new QLineEdit(websiteFrame_);
    websiteEdit_->setObjectName("websiteEdit");
    websiteEdit_->setVisible(false);
    websiteEdit_->setPlaceholderText("website");
    wLayout->addWidget(websiteLabel_);
    wLayout->addWidget(websiteEdit_);
    itemDetailsLayout->addWidget(websiteFrame_);

    itemDetailsLayout->addStretch();
    itemDetailsStack_->addWidget(itemDetailsPage_);
    itemDetailsStack_->setCurrentWidget(itemDetailsEmptyPage_);

    itemsLayout->addStretch();

    // --- Profile detail stack (change master password, settings) ---
    profilePage_ = new QWidget(detailsStack_);
    QVBoxLayout *profileLayout = new QVBoxLayout(profilePage_);
    profileLayout->setContentsMargins(0,0,0,0);
    profileLayout->setSpacing(14);

    profileDetailsHeading_ = new QLabel("", profilePage_);
    profileDetailsHeading_->setObjectName("sectionHeading");
    profileLayout->addWidget(profileDetailsHeading_);

    profileDetailsStack_ = new QStackedWidget(profilePage_);
    profileDetailsStack_->setObjectName("profileDetailsStack");
    profileLayout->addWidget(profileDetailsStack_);

    // Empty placeholder until a profile action is chosen
    profileDetailsEmptyPage_ = new QWidget(profilePage_);
    profileDetailsStack_->addWidget(profileDetailsEmptyPage_);

    // Change master password page
    changeMasterFrame_ = new QFrame(profilePage_);
    changeMasterFrame_->setObjectName("infoCard");
    changeMasterFrame_->setVisible(true);

    QVBoxLayout *cmLayout = new QVBoxLayout(changeMasterFrame_);
    cmLayout->setContentsMargins(8,8,8,8);
    cmLayout->setSpacing(8);

    QLabel *cmTitle = new QLabel("Change master password", changeMasterFrame_);
    cmTitle->setObjectName("infoLabel");
    cmLayout->addWidget(cmTitle);

    QLabel *currentLabel = new QLabel("Current master password", changeMasterFrame_);
    currentLabel->setObjectName("infoLabel");
    cmLayout->addWidget(currentLabel);

    currentMasterEdit_ = new QLineEdit(changeMasterFrame_);
    currentMasterEdit_->setObjectName("passwordEdit");
    currentMasterEdit_->setEchoMode(QLineEdit::Password);
    cmLayout->addWidget(currentMasterEdit_);

    QLabel *newLabel = new QLabel("New master password", changeMasterFrame_);
    newLabel->setObjectName("infoLabel");
    cmLayout->addWidget(newLabel);

    newMasterEdit_ = new QLineEdit(changeMasterFrame_);
    newMasterEdit_->setObjectName("passwordEdit");
    newMasterEdit_->setEchoMode(QLineEdit::Password);
    cmLayout->addWidget(newMasterEdit_);

    QLabel *confirmLabel = new QLabel("Confirm new password", changeMasterFrame_);
    confirmLabel->setObjectName("infoLabel");
    cmLayout->addWidget(confirmLabel);

    confirmMasterEdit_ = new QLineEdit(changeMasterFrame_);
    confirmMasterEdit_->setObjectName("passwordEdit");
    confirmMasterEdit_->setEchoMode(QLineEdit::Password);
    cmLayout->addWidget(confirmMasterEdit_);

    QWidget *cmButtonsRow = new QWidget(changeMasterFrame_);
    QHBoxLayout *cmButtonsLayout = new QHBoxLayout(cmButtonsRow);
    cmButtonsLayout->setContentsMargins(0,0,0,0);
    cmButtonsLayout->setSpacing(8);

    applyMasterPassBtn_ = new QPushButton("Save", cmButtonsRow);
    applyMasterPassBtn_->setObjectName("saveBtn");
    cmButtonsLayout->addWidget(applyMasterPassBtn_);

    QPushButton *cancelChangeMasterBtn = new QPushButton("Cancel", cmButtonsRow);
    cancelChangeMasterBtn->setObjectName("cancelBtn");
    cmButtonsLayout->addWidget(cancelChangeMasterBtn);

    cmButtonsLayout->addStretch();
    cmLayout->addWidget(cmButtonsRow);

    // Settings page (lockout, etc.)
    profileSettingsFrame_ = new QFrame(profilePage_);
    profileSettingsFrame_->setObjectName("infoCard");
    profileSettingsFrame_->setVisible(true);

    QVBoxLayout *psLayout = new QVBoxLayout(profileSettingsFrame_);
    psLayout->setContentsMargins(8,8,8,8);
    psLayout->setSpacing(8);

    QLabel *settingsTitle = new QLabel("Settings", profileSettingsFrame_);
    settingsTitle->setObjectName("infoLabel");
    psLayout->addWidget(settingsTitle);

    QLabel *lockoutLabel = new QLabel("Lockout duration (Default 60 sec)", profileSettingsFrame_);
    lockoutLabel->setObjectName("infoLabel");
    psLayout->addWidget(lockoutLabel);

    lockoutDurationSpin_ = new QSpinBox(profileSettingsFrame_);
    lockoutDurationSpin_->setRange(10, 3600);
    if (ctx_) {
        lockoutDurationSpin_->setValue(ctx_->getLockoutSeconds());
    } else {
        lockoutDurationSpin_->setValue(60);
    }
    psLayout->addWidget(lockoutDurationSpin_);

    applySettingsBtn_ = new QPushButton("Apply", profileSettingsFrame_);
    applySettingsBtn_->setObjectName("saveBtn");
    psLayout->addWidget(applySettingsBtn_);
    psLayout->addStretch();

    profileDetailsStack_->addWidget(changeMasterFrame_);
    profileDetailsStack_->addWidget(profileSettingsFrame_);

    // start with empty page until user clicks an action
    showProfileDetailsPage(profileDetailsEmptyPage_, "");
    profileLayout->addStretch();
    detailsStack_->addWidget(itemsPage_);
    detailsStack_->addWidget(profilePage_);
    detailsStack_->setCurrentWidget(itemsPage_);

    rootLayout->addWidget(details, 1);


    // Connections
    connect(middleList_, &QListWidget::currentItemChanged, this, &MainWindow::onEntrySelected);
    connect(addNewBtn_, &QPushButton::clicked, this, &MainWindow::onNewItemClicked);
    connect(editBtn_, &QPushButton::clicked, this, &MainWindow::onEditClicked);
    connect(saveBtn_, &QPushButton::clicked, this, &MainWindow::onSaveClicked);
    connect(cancelBtn_, &QPushButton::clicked, this, &MainWindow::onCancelClicked);
    connect(searchBar_, &QLineEdit::textChanged, this, &MainWindow::onSearchTextChanged);
    connect(showPassBtn_, &QPushButton::clicked, this, &MainWindow::onToggleShowPassword);
    connect(deleteBtn_, &QPushButton::clicked, this, &MainWindow::onDeleteClicked);
    connect(confirmDeleteBtn_, &QPushButton::clicked, this, &MainWindow::onConfirmDeleteClicked);
    connect(cancelDeleteBtn_, &QPushButton::clicked, this, &MainWindow::onCancelDeleteClicked);
    connect(generatePasswordBtn_, &QPushButton::clicked, this, &MainWindow::onGeneratePasswordClicked);
    connect(lowercaseCheckBox_, &QCheckBox::toggled, this, &MainWindow::onGeneratorCategoryToggled);
    connect(uppercaseCheckBox_, &QCheckBox::toggled, this, &MainWindow::onGeneratorCategoryToggled);
    connect(digitsCheckBox_,    &QCheckBox::toggled, this, &MainWindow::onGeneratorCategoryToggled);
    connect(symbolsCheckBox_,   &QCheckBox::toggled, this, &MainWindow::onGeneratorCategoryToggled);

    // Keep the value label in sync with the slider
    connect(passwordLengthSlider_, &QSlider::valueChanged, this, &MainWindow::onGeneratorLengthChanged);

    // Close button to hide the frame
    connect(closeGeneratorBtn_, &QPushButton::clicked, this, &MainWindow::onCloseGeneratorClicked);

    connect(passwordEdit_, &QLineEdit::textChanged, this, &MainWindow::onPasswordEditTextChanged);

    // Sidebar switching between Profile and All Items
    connect(sidebarList_, &QListWidget::currentRowChanged,
            this, &MainWindow::onSidebarSelectionChanged);

    // Change master password button
    connect(applyMasterPassBtn_, &QPushButton::clicked,
            this, &MainWindow::onChangeMasterPasswordClicked);

    // Cancel change master password: clear fields
    connect(cancelChangeMasterBtn, &QPushButton::clicked, [this]() {
        if (currentMasterEdit_)  currentMasterEdit_->clear();
        if (newMasterEdit_)      newMasterEdit_->clear();
        if (confirmMasterEdit_)  confirmMasterEdit_->clear();
    });

    // Profile actions
    connect(profileChangeMasterBtn_, &QPushButton::clicked, this, &MainWindow::onProfileChangeMasterClicked);
    connect(profileSettingsBtn_, &QPushButton::clicked, this, &MainWindow::onProfileSettingsClicked);
    connect(profileLogoutBtn_, &QPushButton::clicked, this, &MainWindow::onLogoutClicked);
    connect(applySettingsBtn_, &QPushButton::clicked, this, &MainWindow::onApplySettingsClicked);
}

void MainWindow::applyStyle()
{
    QString qss = R"(
        QMainWindow { background: #ffffff; }

        QWidget#sidebar {
            background: #ffffff;
            border: 2px solid #e2e8f0;
            border-radius: 8px;
        }

        QLabel#avatar {
            background: qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #0572EC, stop:1 #22c55e);
            color: #05333d;
            border-radius: 8px;
            font-weight: 700;
            font-size: 16px;
        }

        QLabel#sidebarTitle { color: #0f172a; font-size: 16px; font-weight: 600; }
        QLabel#sidebarSubtitle { color: #475569; font-size: 11px; }

        QListWidget#sidebarList {
            background: transparent;
            border: none;
            color: #1f2937;
            font-size: 14px;
        }
        QListWidget#sidebarList::item { padding: 8px 6px; }
        QListWidget#sidebarList::item:selected {
            background: rgba(3,100,211,0.14);
            color: #0f172a;
            border-radius: 6px;
        }

        QWidget#middle {
            background: #ffffff;
            border: 2px solid #e2e8f0;
            border-radius: 8px;
        }

        QCheckBox {
            color: #0f172a;
            font-size: 12px;
        }

        QLineEdit#searchBar {
            background: #ffffff;
            color: #0f172a;
            border: 1px solid #cbd5e1;
            border-radius: 8px;
            padding: 8px;
        }

        QPushButton#headerNewBtn {
            background: #0364D3;
            color: white;
            border: none;
            padding: 8px 12px;
            border-radius: 8px;
            font-weight: 600;
        }
        QPushButton#headerNewBtn:hover { background: #0572EC; }

        QLabel#sectionHeading { color: #475569; font-size: 11px; margin-top:6px; }

        QListWidget#middleList {
            background: transparent;
            color: #0f172a;
        }
        QListWidget#middleList::item {
            padding: 10px;
            margin-bottom: 6px;
            border-radius: 8px;
        }
        QListWidget#middleList::item:hover {
            background: rgba(3,100,211,0.08);
        }
        QListWidget#middleList::item:selected {
            background: rgba(3,100,211,0.14);
            color: #0f172a;
        }

        QWidget#details {
            background: #ffffff;
            border-radius: 8px;
            border: 2px solid #e2e8f0;
        }

        QLabel#bigIcon {
            background: qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #0572EC, stop:1 #22c55e);
            border-radius: 10px;
            color: #05333d;
            font-weight: 700;
            font-size: 28px;
        }

        QLabel#titleLabel { color: #0f172a; font-size: 22px; font-weight: 700; }
        QLineEdit#titleEdit { background: #ffffff; color: #0f172a; border: 1px solid #cbd5e1; border-radius: 6px; padding: 6px; font-size: 18px; }

        QLabel#metaLabel { color: #475569; font-size: 12px; }

        QPushButton#editBtn {
            background: #e2e8f0;
            color: #0f172a;
            border: 1px solid #cbd5e1;
            padding: 6px 12px;
            border-radius: 10px;
        }
        QPushButton#editBtn:hover { background: #d7deeb; color: #0f172a; }

        QPushButton#saveBtn {
            background: #0364D3;
            color: white;
            border: none;
            padding: 6px 12px;
            border-radius: 10px;
        }
        QPushButton#cancelBtn {
            background: #e2e8f0;
            color: #0f172a;
            border: 1px solid #cbd5e1;
            padding: 6px 12px;
            border-radius: 10px;
        }

        QPushButton#deleteBtn {
            background: #e2e8f0;
            color: #ef4444;
            border: 1px solid #cbd5e1;
            padding: 6px 12px;
            border-radius: 10px;
            font-size: 16px;
        }
        QPushButton#deleteBtn:hover { background: #d7deeb; }

        QPushButton#confirmDeleteBtn {
            background: #ef4444;
            color: white;
            border: none;
            padding: 6px 10px;
            border-radius: 8px;
        }
        QPushButton#cancelDeleteBtn {
            background: #e2e8f0;
            color: #0f172a;
            border: 1px solid #cbd5e1;
            padding: 6px 10px;
            border-radius: 8px;
        }

        QFrame#infoCard {
            background: #f8fafc;
            border: 2px solid #e2e8f0;
            border-radius: 8px;
            padding: 8px;
        }
        QLabel#infoLabel { color: #0ea5e9; font-size: 12px; }
        QLabel#infoValue { color: #0f172a; font-size: 14px; font-weight: 500; min-height: 28px; padding-top: 4px; padding-bottom: 4px; }

        QLineEdit#usernameEdit, QLineEdit#passwordEdit, QLineEdit#websiteEdit {
            min-height: 28px;
            background: #ffffff;
            color: #0f172a;
            border: 1px solid #cbd5e1;
            border-radius: 8px;
            padding: 8px;
            font-size: 14px;
        }

        QPushButton#showPassBtn
        {
            min-width: 36px;
            min-height: 28px;
            max-width: 36px;
            max-height: 28px;
            background: #e2e8f0;
            color: #0f172a;
            border: 1px solid #cbd5e1;
            border-radius: 8px;
            padding: 0px;
            font-size: 14px;
        }

        QPushButton#generatePasswordBtn,
        QPushButton#closeGeneratorBtn {
            min-width: 36px;
            min-height: 28px;
            max-width: 60px;
            max-height: 28px;
            background: #e2e8f0;
            color: #0f172a;
            border: 1px solid #cbd5e1;
            border-radius: 8px;
            padding: 0 8px;
            font-size: 14px;
        }

        QLabel#lengthLabel {
            color: #0ea5e9;
            font-size: 12px;
        }

        QProgressBar#passwordStrengthBar {
            background: #e5e7eb;
            border-radius: 4px;
            border: 1px solid #cbd5e1;
        }
        QProgressBar#passwordStrengthBar::chunk {
            background-color: #0364D3;
            border-radius: 4px;
        }

        QLabel#footerText { color: #475569; font-size: 12px; }
        QLabel#footerLabel { color: #64748b; font-size: 11px; }
    )";

    this->setStyleSheet(qss);
}
