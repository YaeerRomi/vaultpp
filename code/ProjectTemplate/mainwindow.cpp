#include "mainwindow.h"

#include "applicationcontext.h"
#include "item.h"
#include "vaultcontroller.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QListWidget>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QFrame>
#include <QSpacerItem>
#include <QGroupBox>
#include <QScrollArea>
#include <QFont>
#include <QListWidgetItem>
#include <QApplication>
#include <QMessageBox>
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
    passwordRevealed_(false)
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

    if (middleList_->count() > 0) middleList_->setCurrentRow(0);
    onEntrySelected();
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
    if (showPassBtn_) showPassBtn_->setText("Show");

    QListWidgetItem *it = middleList_->currentItem();
    if (!it) {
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
    if (website.isEmpty()) website = QStringLiteral("<website>");
    if (password.isEmpty()) password = QStringLiteral("<password>");

    titleLabel_->setText(title);
    usernameLabel_->setText(username);
    // show masked in view by default (unless passwordRevealed_ true)
    passwordLabel_->setText(QString::fromUtf8("••••••••••"));
    websiteLabel_->setText(website);
    QString ico = title.left(2).toUpper();
    if (ico.isEmpty()) ico = QStringLiteral("—");
    iconLabel_->setText(ico);
    metaLabel_->setText(username);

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
    addEntry("<untitled>", "", "", "");
    selectEntry(middleList_->count() - 1);
    enterEditMode();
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

    if (editing_) {
        // editing: toggle passwordEdit echo mode
        if (!passwordEdit_) return;
        if (passwordEdit_->echoMode() == QLineEdit::Password) {
            passwordEdit_->setEchoMode(QLineEdit::Normal);
            showPassBtn_->setText("Hide");
        } else {
            passwordEdit_->setEchoMode(QLineEdit::Password);
            showPassBtn_->setText("Show");
        }
    } else {
        // view mode: toggle label between masked and plaintext (not editable)
        QString password = it->data(PasswordRole).toString();
        if (password.isEmpty()) password = QStringLiteral("<password>");

        passwordRevealed_ = !passwordRevealed_;
        if (passwordRevealed_) {
            passwordLabel_->setText(password);
            showPassBtn_->setText("Hide");
        } else {
            passwordLabel_->setText(QString::fromUtf8("••••••••••"));
            showPassBtn_->setText("Show");
        }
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
    showPassBtn_->setText("Eye");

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

    // showPassBtn remains visible in view mode
    showPassBtn_->setVisible(true);
    qDebug() << "MainWindow::exitEditMode finished";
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
    QString username = QString::fromStdString(ctx_->getCurrentUser()->getUsername());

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

    QLabel *heading = new QLabel("ALL ITEMS", middle);
    heading->setObjectName("sectionHeading");
    midLayout->addWidget(heading);

    middleList_ = new QListWidget(middle);
    middleList_->setObjectName("middleList");
    middleList_->setSpacing(6);
    middleList_->setSelectionMode(QAbstractItemView::SingleSelection);
    midLayout->addWidget(middleList_, 1);

    rootLayout->addWidget(middle);

    // ---------------- Right Details Pane ----------------
    QWidget *details = new QWidget(central);
    details->setObjectName("details");
    QVBoxLayout *detLayout = new QVBoxLayout(details);
    detLayout->setContentsMargins(18,18,18,18);
    detLayout->setSpacing(14);

    QWidget *topRow = new QWidget(details);
    QHBoxLayout *topRowLayout = new QHBoxLayout(topRow);
    topRowLayout->setContentsMargins(0,0,0,0);
    topRowLayout->setSpacing(12);

    iconLabel_ = new QLabel(topRow);
    iconLabel_->setFixedSize(88,88);
    iconLabel_->setText("Lo");
    iconLabel_->setAlignment(Qt::AlignCenter);
    iconLabel_->setObjectName("bigIcon");
    topRowLayout->addWidget(iconLabel_);

    // Title area: label + edit (stacked via visibility)
    QVBoxLayout *titleColumn = new QVBoxLayout();
    titleLabel_ = new QLabel("LondonHydro", topRow);
    titleLabel_->setObjectName("titleLabel");
    titleEdit_ = new QLineEdit(topRow);
    titleEdit_->setObjectName("titleEdit");
    titleEdit_->setVisible(false);
    titleColumn->addWidget(titleLabel_);
    titleColumn->addWidget(titleEdit_);
    metaLabel_ = new QLabel(username, topRow);
    metaLabel_->setObjectName("metaLabel");
    titleColumn->addWidget(metaLabel_);
    topRowLayout->addLayout(titleColumn);

    topRowLayout->addStretch();

    // Edit / Save / Cancel / Delete buttons
    editBtn_ = new QPushButton("Edit", topRow);
    editBtn_->setObjectName("editBtn");
    topRowLayout->addWidget(editBtn_);
    saveBtn_ = new QPushButton("Save", topRow);
    saveBtn_->setObjectName("saveBtn");
    saveBtn_->setVisible(false);
    topRowLayout->addWidget(saveBtn_);
    cancelBtn_ = new QPushButton("Cancel", topRow);
    cancelBtn_->setObjectName("cancelBtn");
    cancelBtn_->setVisible(false);
    topRowLayout->addWidget(cancelBtn_);

    deleteBtn_ = new QPushButton("Delete", topRow);
    deleteBtn_->setObjectName("deleteBtn");
    deleteBtn_->setVisible(false);
    deleteBtn_->setToolTip("Delete this entry");
    deleteBtn_->setFixedWidth(48);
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

    detLayout->addWidget(topRow);

    // username card: label + editor (shared height)
    QFrame *usernameFrame = new QFrame(details);
    usernameFrame->setObjectName("infoCard");
    QVBoxLayout *uLayout = new QVBoxLayout(usernameFrame);
    uLayout->setSpacing(8);
    uLayout->setContentsMargins(8,8,8,8);

    QLabel *uLabel = new QLabel("username", usernameFrame);
    uLabel->setObjectName("infoLabel");
    uLayout->addWidget(uLabel);

    QWidget *uContentRow = new QWidget(usernameFrame);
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
    usernameEdit_->setMinimumHeight(28);
    usernameEdit_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    uRowLayout->addWidget(usernameLabel_, 1);
    uRowLayout->addWidget(usernameEdit_, 1);

    uLayout->addWidget(uContentRow);
    detLayout->addWidget(usernameFrame);

    // password card: label + editor + eye (shared height)
    QFrame *passwordFrame = new QFrame(details);
    passwordFrame->setObjectName("infoCard");
    QVBoxLayout *pwLayoutOuter = new QVBoxLayout(passwordFrame);
    pwLayoutOuter->setSpacing(8);
    pwLayoutOuter->setContentsMargins(8,8,8,8);

    QLabel *pLabel = new QLabel("password", passwordFrame);
    pLabel->setObjectName("infoLabel");
    pwLayoutOuter->addWidget(pLabel);

    QWidget *pwContentRow = new QWidget(passwordFrame);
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
    passwordEdit_->setMinimumHeight(28);
    passwordEdit_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    showPassBtn_ = new QPushButton("Show", pwContentRow);
    showPassBtn_->setObjectName("showPassBtn");
    showPassBtn_->setVisible(true); // always visible
    showPassBtn_->setFixedSize(36, 28);

    pwRowLayout->addWidget(passwordLabel_, 1);
    pwRowLayout->addWidget(passwordEdit_, 1);
    pwRowLayout->addWidget(showPassBtn_);

    pwLayoutOuter->addWidget(pwContentRow);
    detLayout->addWidget(passwordFrame);

    // website card: label + editor
    QFrame *websiteFrame = new QFrame(details);
    websiteFrame->setObjectName("infoCard");
    QVBoxLayout *wLayout = new QVBoxLayout(websiteFrame);
    QLabel *wLabel = new QLabel("website", websiteFrame);
    wLabel->setObjectName("infoLabel");
    wLayout->addWidget(wLabel);
    websiteLabel_ = new QLabel("<website>", websiteFrame);
    websiteLabel_->setObjectName("infoValue");
    websiteEdit_ = new QLineEdit(websiteFrame);
    websiteEdit_->setObjectName("websiteEdit");
    websiteEdit_->setVisible(false);
    wLayout->addWidget(websiteLabel_);
    wLayout->addWidget(websiteEdit_);
    detLayout->addWidget(websiteFrame);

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
}

void MainWindow::applyStyle()
{
    QString qss = R"(
        QMainWindow { background: #0b0b0d; }

        QWidget#sidebar {
            background: qlineargradient(x1:0,y1:0, x2:0,y2:1, stop:0 #131313, stop:1 #0f0f10);
            border-radius: 8px;
        }

        QLabel#avatar {
            background: qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #7aa2ff, stop:1 #a18cff);
            color: black;
            border-radius: 8px;
            font-weight: 700;
            font-size: 16px;
        }

        QLabel#sidebarTitle { color: white; font-size: 16px; font-weight: 600; }
        QLabel#sidebarSubtitle { color: #9ca3af; font-size: 11px; }

        QListWidget#sidebarList {
            background: transparent;
            border: none;
            color: #d1d5db;
            font-size: 14px;
        }
        QListWidget#sidebarList::item { padding: 8px 6px; }
        QListWidget#sidebarList::item:selected {
            background: rgba(255,255,255,0.06);
            color: white;
            border-radius: 6px;
        }

        QWidget#middle {
            background: #0f1011;
            border-radius: 8px;
        }

        QLineEdit#searchBar {
            background: #0b0b0d;
            color: #d1d5db;
            border: 1px solid rgba(255,255,255,0.04);
            border-radius: 8px;
            padding: 8px;
        }

        QPushButton#headerNewBtn {
            background: #ef4444;
            color: white;
            border: none;
            padding: 8px 12px;
            border-radius: 8px;
            font-weight: 600;
        }
        QPushButton#headerNewBtn:hover { background: #f87171; }

        QLabel#sectionHeading { color: #8b8b90; font-size: 11px; margin-top:6px; }

        QListWidget#middleList {
            background: transparent;
            border: none;
            color: white;
        }
        QListWidget#middleList::item {
            padding: 10px;
            margin-bottom: 6px;
            border-radius: 8px;
        }
        QListWidget#middleList::item:selected {
            background: rgba(255,255,255,0.07);
        }

        QWidget#details {
            background: #0b0b0d;
            border-radius: 8px;
        }

        QLabel#bigIcon {
            background: #cfcff6;
            border-radius: 10px;
            color: black;
            font-weight: 700;
            font-size: 28px;
        }

        QLabel#titleLabel { color: white; font-size: 22px; font-weight: 700; }
        QLineEdit#titleEdit { background: #121212; color: white; border: 1px solid rgba(255,255,255,0.04); border-radius: 6px; padding: 6px; font-size: 18px; }

        QLabel#metaLabel { color: #9aa0a6; font-size: 12px; }

        QPushButton#editBtn {
            background: transparent;
            color: #d1d5db;
            border: 1px solid rgba(255,255,255,0.04);
            padding: 6px 10px;
            border-radius: 8px;
        }
        QPushButton#editBtn:hover { background: rgba(255,255,255,0.03); color: white; }

        QPushButton#saveBtn {
            background: #10b981;
            color: white;
            border: none;
            padding: 6px 10px;
            border-radius: 8px;
        }
        QPushButton#cancelBtn {
            background: transparent;
            color: #d1d5db;
            border: 1px solid rgba(255,255,255,0.04);
            padding: 6px 10px;
            border-radius: 8px;
        }

        QPushButton#deleteBtn {
            background: transparent;
            color: #f97373;
            border: none;
            font-size: 16px;
        }
        QPushButton#deleteBtn:hover { background: rgba(255,0,0,0.04); }

        QPushButton#confirmDeleteBtn {
            background: #f44336;
            color: white;
            border: none;
            padding: 6px 10px;
            border-radius: 8px;
        }
        QPushButton#cancelDeleteBtn {
            background: transparent;
            color: #d1d5db;
            border: 1px solid rgba(255,255,255,0.04);
            padding: 6px 10px;
            border-radius: 8px;
        }

        QFrame#infoCard {
            background: #121212;
            border: 1px solid rgba(255,255,255,0.04);
            border-radius: 8px;
            padding: 8px;
        }
        QLabel#infoLabel { color: #a78bfa; font-size: 12px; }
        QLabel#infoValue { color: white; font-size: 14px; font-weight: 500; min-height: 28px; padding-top: 4px; padding-bottom: 4px; }

        QLineEdit#usernameEdit, QLineEdit#passwordEdit, QLineEdit#websiteEdit {
            min-height: 28px;
            background: #0e0e10;
            color: white;
            border: 1px solid rgba(255,255,255,0.04);
            border-radius: 6px;
            padding: 6px;
            font-size: 14px;
        }

        QPushButton#showPassBtn {
            min-width: 36px;
            min-height: 28px;
            max-width: 36px;
            max-height: 28px;
            background: transparent;
            color: #d1d5db;
            border: 1px solid rgba(255,255,255,0.04);
            border-radius: 6px;
            padding: 0px;
            font-size: 14px;
        }

        QLabel#footerText { color: #8b8b90; font-size: 12px; }
        QLabel#footerLabel { color: #7c7f87; font-size: 11px; }
    )";

    centralWidget()->setStyleSheet(qss);
}
