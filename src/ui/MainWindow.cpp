#include "MainWindow.h"
#include "Dialogs.h"
#include "IconHelper.h"

#include <QApplication>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QScrollArea>
#include <QVBoxLayout>

namespace campus::ui {

namespace {

QFrame* createStatCard(const QString& title, const QString& accentHex, QLabel*& outValueLabel, QWidget* parent) {
    auto* card = new QFrame(parent);
    card->setObjectName("StatCard");
    auto* lay = new QVBoxLayout(card);
    lay->setContentsMargins(18, 16, 18, 16);
    lay->setSpacing(6);

    auto* lbl = new QLabel(title, card);
    lbl->setObjectName("StatLabel");
    outValueLabel = new QLabel("0", card);
    outValueLabel->setObjectName("StatValue");
    outValueLabel->setStyleSheet(QString("color: %1; font-size: 28px; font-weight: 700; background: transparent;").arg(accentHex));

    lay->addWidget(lbl);
    lay->addWidget(outValueLabel);
    return card;
}

QTableWidgetItem* makeStatusCell(const std::string& status) {
    auto* item = new QTableWidgetItem(QString::fromStdString(status));
    if (status == "Active" || status == "Pending") {
        item->setForeground(QColor("#F59E0B"));
    } else if (status == "Approved" || status == "Claimed") {
        item->setForeground(QColor("#22D3EE"));
    } else if (status == "Returned") {
        item->setForeground(QColor("#10B981"));
    } else if (status == "Rejected") {
        item->setForeground(QColor("#F43F5E"));
    }
    return item;
}

} // namespace

MainWindow::MainWindow(services::CampusService* service, QWidget* parent)
    : QMainWindow(parent), service_(service) {
    setWindowTitle("Smart Campus Lost & Found System — C++17 / Qt 6 / DSA");
    resize(1340, 840);
    setMinimumSize(1020, 680);

    toastTimer_ = new QTimer(this);
    toastTimer_->setSingleShot(true);
    connect(toastTimer_, &QTimer::timeout, this, [this]() {
        if (toastBanner_) toastBanner_->hide();
    });

    setupShell();
    navigateTo(PageIndex::Login);
}

void MainWindow::setupShell() {
    rootContainer_ = new QWidget(this);
    setCentralWidget(rootContainer_);

    auto* outerLayout = new QHBoxLayout(rootContainer_);
    outerLayout->setContentsMargins(0, 0, 0, 0);
    outerLayout->setSpacing(0);

    // ==================== Left Sidebar ====================
    sidebar_ = new QFrame(rootContainer_);
    sidebar_->setObjectName("Sidebar");
    sidebar_->setFixedWidth(242);
    auto* sideLay = new QVBoxLayout(sidebar_);
    sideLay->setContentsMargins(8, 16, 8, 14);
    sideLay->setSpacing(3);

    auto* brandTitle = new QLabel("Smart Campus", sidebar_);
    brandTitle->setObjectName("BrandTitle");
    brandTitle->setContentsMargins(10, 0, 10, 0);
    auto* brandSub = new QLabel("LOST & FOUND SYSTEM", sidebar_);
    brandSub->setObjectName("BrandSubtitle");
    brandSub->setContentsMargins(10, 0, 10, 10);
    sideLay->addWidget(brandTitle);
    sideLay->addWidget(brandSub);

    auto* navContent = new QWidget();
    navContent->setObjectName("NavContent");
    auto* navLay = new QVBoxLayout(navContent);
    navLay->setContentsMargins(0, 0, 0, 0);
    navLay->setSpacing(3);

    auto* navScroll = new QScrollArea(sidebar_);
    navScroll->setObjectName("NavScrollArea");
    navScroll->setFrameShape(QFrame::NoFrame);
    navScroll->setWidgetResizable(true);
    navScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    navScroll->setWidget(navContent);
    sideLay->addWidget(navScroll, 1);

    auto makeNavBtn = [&](const QString& text, const QIcon& icon, PageIndex target) -> QPushButton* {
        auto* btn = new QPushButton(icon, "  " + text, navContent);
        btn->setObjectName("NavButton");
        btn->setCursor(Qt::PointingHandCursor);
        btn->setProperty("active", false);
        connect(btn, &QPushButton::clicked, this, [this, target]() { navigateTo(target); });
        navLay->addWidget(btn);
        return btn;
    };

    auto addSection = [&](const QString& text) -> QLabel* {
        auto* lbl = new QLabel(text, navContent);
        lbl->setObjectName("NavSectionLabel");
        navLay->addWidget(lbl);
        return lbl;
    };

    addSection("CAMPUS OVERVIEW");
    navDashboard_ = makeNavBtn("Dashboard", IconHelper::dashboard(), PageIndex::Dashboard);
    navLost_ = makeNavBtn("Lost Items", IconHelper::lost(), PageIndex::LostItems);
    navFound_ = makeNavBtn("Found Items", IconHelper::found(), PageIndex::FoundItems);
    navSearchMatch_ = makeNavBtn("Search && Smart Match", IconHelper::search(), PageIndex::SearchMatches);

    addSection("REPORT & CLAIMS");
    navReportLost_ = makeNavBtn("Report Lost Item", IconHelper::plus("#F43F5E"), PageIndex::ReportLost);
    navReportFound_ = makeNavBtn("Report Found Item", IconHelper::plus("#10B981"), PageIndex::ReportFound);
    navSubmitClaim_ = makeNavBtn("Submit Claim", IconHelper::claim(), PageIndex::SubmitClaim);
    navMyClaims_ = makeNavBtn("My Claims", IconHelper::claim("#22D3EE"), PageIndex::MyClaims);

    adminSectionLabel_ = addSection("ADMINISTRATION");
    navAdminClaims_ = makeNavBtn("Claim Queue (FIFO)", IconHelper::shield(), PageIndex::AdminClaims);
    navAdminItems_ = makeNavBtn("Item Management", IconHelper::inventory(), PageIndex::AdminItems);

    addSection("SYSTEM & DSA");
    navActivity_ = makeNavBtn("Activity && Undo", IconHelper::history(), PageIndex::ActivityUndo);
    navDsaLab_ = makeNavBtn("DSA Lab (Interactive)", IconHelper::lab(), PageIndex::DsaLab);
    navStats_ = makeNavBtn("Statistics && About", IconHelper::chart(), PageIndex::StatsAbout);

    navLay->addStretch();

    switchRoleBtn_ = new QPushButton(IconHelper::logout(), "  Switch Role / Logout", sidebar_);
    switchRoleBtn_->setObjectName("NavButton");
    switchRoleBtn_->setCursor(Qt::PointingHandCursor);
    connect(switchRoleBtn_, &QPushButton::clicked, this, [this]() {
        currentRole_.clear();
        currentUser_.clear();
        navigateTo(PageIndex::Login);
    });
    sideLay->addWidget(switchRoleBtn_);

    outerLayout->addWidget(sidebar_);

    // ==================== Right Content Area ====================
    auto* rightCol = new QWidget(rootContainer_);
    auto* rightLay = new QVBoxLayout(rightCol);
    rightLay->setContentsMargins(0, 0, 0, 0);
    rightLay->setSpacing(0);

    // Top Header Bar
    topBar_ = new QFrame(rightCol);
    topBar_->setObjectName("TopBar");
    topBar_->setFixedHeight(66);
    auto* topLay = new QHBoxLayout(topBar_);
    topLay->setContentsMargins(24, 10, 24, 10);

    auto* titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);
    pageTitleLabel_ = new QLabel("Dashboard", topBar_);
    pageTitleLabel_->setObjectName("PageTitle");
    pageSubtitleLabel_ = new QLabel("Campus repository & live DSA analytics", topBar_);
    pageSubtitleLabel_->setObjectName("PageSubtitle");
    titleCol->addWidget(pageTitleLabel_);
    titleCol->addWidget(pageSubtitleLabel_);

    roleBadgeLabel_ = new QLabel("Role: Guest", topBar_);
    roleBadgeLabel_->setObjectName("RoleBadge");

    topLay->addLayout(titleCol, 1);
    topLay->addWidget(roleBadgeLabel_);
    rightLay->addWidget(topBar_);

    // Toast Notification Banner
    toastBanner_ = new QFrame(rightCol);
    toastBanner_->setObjectName("ToastBanner");
    toastBanner_->hide();
    auto* toastLay = new QHBoxLayout(toastBanner_);
    toastLay->setContentsMargins(16, 8, 16, 8);
    toastLabel_ = new QLabel(toastBanner_);
    toastLabel_->setObjectName("ToastText");
    toastLabel_->setWordWrap(true);
    auto* toastClose = new QPushButton("Dismiss", toastBanner_);
    toastClose->setMaximumWidth(84);
    connect(toastClose, &QPushButton::clicked, toastBanner_, &QWidget::hide);
    toastLay->addWidget(toastLabel_, 1);
    toastLay->addWidget(toastClose);

    auto* toastWrap = new QVBoxLayout();
    toastWrap->setContentsMargins(24, 10, 24, 0);
    toastWrap->addWidget(toastBanner_);
    rightLay->addLayout(toastWrap);

    // Main Stacked Pages (15 screens)
    stack_ = new QStackedWidget(rightCol);
    // Each page sits in a scroll area so that on short windows / high display scaling
    // the content scrolls instead of being squeezed (which clipped text and fields).
    auto addPage = [this](QWidget* page) {
        auto* scroll = new QScrollArea(stack_);
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setWidgetResizable(true);
        scroll->setWidget(page);
        stack_->addWidget(scroll);
    };
    addPage(buildLoginPage());                                               // 0: Login
    addPage(buildDashboardPage());                                           // 1: Dashboard
    addPage(buildItemBrowsePage("Lost", lostView_, false));                  // 2: Lost Items
    addPage(buildItemBrowsePage("Found", foundView_, false));                // 3: Found Items
    addPage(buildReportItemPage("Lost", reportLostForm_));                   // 4: Report Lost
    addPage(buildReportItemPage("Found", reportFoundForm_));                 // 5: Report Found
    addPage(buildItemDetailsPage());                                         // 6: Item Details
    addPage(buildSearchMatchesPage());                                       // 7: Search & Smart Matches
    addPage(buildSubmitClaimPage());                                         // 8: Submit Claim
    addPage(buildMyClaimsPage());                                            // 9: My Claims
    addPage(buildAdminClaimsPage());                                         // 10: Admin Claims
    addPage(buildItemBrowsePage("All", adminItemsView_, true));              // 11: Admin Item Management
    addPage(buildActivityUndoPage());                                        // 12: Activity & Undo
    dsaLab_ = new DsaLabWidget(service_, stack_);
    connect(dsaLab_, &DsaLabWidget::notifyUser, this, [this](const QString& m, bool err) { showToast(m, err); });
    connect(dsaLab_, &DsaLabWidget::campusDataModified, this, [this]() { refreshAllViews(); });
    addPage(dsaLab_);                                                        // 13: DSA Lab
    addPage(buildStatsAboutPage());                                          // 14: Statistics & About

    auto* stackWrap = new QVBoxLayout();
    stackWrap->setContentsMargins(24, 14, 24, 20);
    stackWrap->addWidget(stack_, 1);
    rightLay->addLayout(stackWrap, 1);

    outerLayout->addWidget(rightCol, 1);
}

QWidget* MainWindow::buildLoginPage() {
    auto* page = new QWidget(this);
    auto* outer = new QVBoxLayout(page);
    outer->addStretch();

    auto* centerRow = new QHBoxLayout();
    centerRow->addStretch();

    auto* hero = new QFrame(page);
    hero->setObjectName("HeroCard");
    hero->setFixedWidth(560);
    auto* lay = new QVBoxLayout(hero);
    lay->setContentsMargins(34, 30, 34, 30);
    lay->setSpacing(14);

    auto* title = new QLabel("Smart Campus Lost & Found System", hero);
    title->setStyleSheet("font-size: 24px; font-weight: 700; color: #F8FAFC; background: transparent;");
    auto* sub = new QLabel(
        "University DSA Desktop Application — C++17, Qt 6 Widgets & Custom Data Structures\n"
        "(Dynamic Array, Singly Linked List, Stack, FIFO Queue, BST, AVL Tree, Linear/BST Search, Bubble/Selection Sort)",
        hero);
    sub->setObjectName("CardMuted");
    sub->setWordWrap(true);
    lay->addWidget(title);
    lay->addWidget(sub);

    auto* credBox = new QGroupBox("Demo Login Credentials", hero);
    auto* credLay = new QVBoxLayout(credBox);
    auto* credLbl = new QLabel(
        "• Student Role:  Username = student   |   Password = campus123\n"
        "• Admin Role:    Username = admin     |   Password = admin123\n"
        "Or use the one-click role sign-in buttons below.",
        credBox);
    credLbl->setStyleSheet("color: #67E8F9; background: transparent; font-size: 12px;");
    credLay->addWidget(credLbl);
    lay->addWidget(credBox);

    auto* form = new QFormLayout();
    form->setSpacing(10);
    loginRoleCombo_ = new QComboBox(hero);
    loginRoleCombo_->addItems({"Student", "Admin"});
    loginUserEdit_ = new QLineEdit(hero);
    loginUserEdit_->setText("student");
    loginPassEdit_ = new QLineEdit(hero);
    loginPassEdit_->setEchoMode(QLineEdit::Password);
    loginPassEdit_->setText("campus123");

    connect(loginRoleCombo_, &QComboBox::currentTextChanged, this, [this](const QString& r) {
        if (r == "Admin") {
            loginUserEdit_->setText("admin");
            loginPassEdit_->setText("admin123");
        } else {
            loginUserEdit_->setText("student");
            loginPassEdit_->setText("campus123");
        }
    });

    form->addRow("Role:", loginRoleCombo_);
    form->addRow("Username:", loginUserEdit_);
    form->addRow("Password:", loginPassEdit_);
    lay->addLayout(form);

    auto* signInBtn = new QPushButton("Sign In with Credentials", hero);
    signInBtn->setProperty("variant", "primary");
    signInBtn->setMinimumHeight(40);
    connect(signInBtn, &QPushButton::clicked, this, [this]() {
        const QString role = loginRoleCombo_->currentText();
        const QString u = loginUserEdit_->text().trimmed();
        const QString p = loginPassEdit_->text();
        if (role == "Student" && u == "student" && p == "campus123") {
            loginAs("Student", "Campus Student");
        } else if (role == "Admin" && u == "admin" && p == "admin123") {
            loginAs("Admin", "Campus Administrator");
        } else {
            QMessageBox::warning(this, "Invalid Credentials",
                                 "Use student / campus123 for Student, or admin / admin123 for Admin.");
        }
    });
    lay->addWidget(signInBtn);

    auto* quickRow = new QHBoxLayout();
    auto* quickStudent = new QPushButton("Quick Enter: Student Demo", hero);
    quickStudent->setProperty("variant", "accent");
    auto* quickAdmin = new QPushButton("Quick Enter: Admin Demo", hero);
    quickAdmin->setProperty("variant", "success");
    connect(quickStudent, &QPushButton::clicked, this, [this]() { loginAs("Student", "Campus Student"); });
    connect(quickAdmin, &QPushButton::clicked, this, [this]() { loginAs("Admin", "Campus Administrator"); });
    quickRow->addWidget(quickStudent);
    quickRow->addWidget(quickAdmin);
    lay->addLayout(quickRow);

    centerRow->addWidget(hero);
    centerRow->addStretch();
    outer->addLayout(centerRow);
    outer->addStretch();
    return page;
}

QWidget* MainWindow::buildDashboardPage() {
    auto* page = new QWidget(this);
    auto* lay = new QVBoxLayout(page);
    lay->setSpacing(16);

    // KPI Cards Row
    auto* cardsRow = new QHBoxLayout();
    cardsRow->setSpacing(14);
    cardsRow->addWidget(createStatCard("TOTAL LOST ITEMS", "#F43F5E", dashLostVal_, page));
    cardsRow->addWidget(createStatCard("TOTAL FOUND ITEMS", "#10B981", dashFoundVal_, page));
    cardsRow->addWidget(createStatCard("PENDING CLAIMS (FIFO)", "#F59E0B", dashPendingVal_, page));
    cardsRow->addWidget(createStatCard("RETURNED ITEMS", "#22D3EE", dashReturnedVal_, page));
    lay->addLayout(cardsRow);

    // Quick Actions Card
    auto* quickCard = new QFrame(page);
    quickCard->setObjectName("Card");
    auto* qLay = new QVBoxLayout(quickCard);
    qLay->setContentsMargins(18, 14, 18, 14);
    auto* qTitle = new QLabel("Quick Campus Actions", quickCard);
    qTitle->setObjectName("CardTitle");
    qLay->addWidget(qTitle);

    auto* btnRow = new QHBoxLayout();
    auto* bLost = new QPushButton("Report Lost Item", quickCard);
    bLost->setProperty("variant", "danger");
    auto* bFound = new QPushButton("Report Found Item", quickCard);
    bFound->setProperty("variant", "success");
    auto* bMatch = new QPushButton("Search && Smart Matches", quickCard);
    bMatch->setProperty("variant", "primary");
    auto* bClaim = new QPushButton("Submit Claim", quickCard);
    bClaim->setProperty("variant", "accent");
    auto* bLab = new QPushButton("Open Interactive DSA Lab", quickCard);

    connect(bLost, &QPushButton::clicked, this, [this]() { navigateTo(PageIndex::ReportLost); });
    connect(bFound, &QPushButton::clicked, this, [this]() { navigateTo(PageIndex::ReportFound); });
    connect(bMatch, &QPushButton::clicked, this, [this]() { navigateTo(PageIndex::SearchMatches); });
    connect(bClaim, &QPushButton::clicked, this, [this]() { navigateTo(PageIndex::SubmitClaim); });
    connect(bLab, &QPushButton::clicked, this, [this]() { navigateTo(PageIndex::DsaLab); });

    btnRow->addWidget(bLost);
    btnRow->addWidget(bFound);
    btnRow->addWidget(bMatch);
    btnRow->addWidget(bClaim);
    btnRow->addWidget(bLab);
    btnRow->addStretch();
    qLay->addLayout(btnRow);
    lay->addWidget(quickCard);

    // Bottom split: Recent Activity + FIFO Queue Preview
    auto* bottomRow = new QHBoxLayout();
    bottomRow->setSpacing(14);

    auto* actCard = new QFrame(page);
    actCard->setObjectName("Card");
    auto* actLay = new QVBoxLayout(actCard);
    actLay->setContentsMargins(18, 14, 18, 14);
    auto* actHead = new QHBoxLayout();
    auto* actTitle = new QLabel("Recent Activity (LIFO Stack Top Entries)", actCard);
    actTitle->setObjectName("CardTitle");
    auto* viewAllActBtn = new QPushButton("Open Activity && Undo", actCard);
    connect(viewAllActBtn, &QPushButton::clicked, this, [this]() { navigateTo(PageIndex::ActivityUndo); });
    actHead->addWidget(actTitle);
    actHead->addStretch();
    actHead->addWidget(viewAllActBtn);
    actLay->addLayout(actHead);

    dashActivityTable_ = new QTableWidget(actCard);
    dashActivityTable_->setColumnCount(3);
    dashActivityTable_->setHorizontalHeaderLabels({"Timestamp", "Actor", "Description"});
    dashActivityTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    dashActivityTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    dashActivityTable_->setAlternatingRowColors(true);
    actLay->addWidget(dashActivityTable_, 1);

    auto* qPreviewCard = new QFrame(page);
    qPreviewCard->setObjectName("Card");
    qPreviewCard->setFixedWidth(350);
    auto* qpLay = new QVBoxLayout(qPreviewCard);
    qpLay->setContentsMargins(18, 14, 18, 14);
    auto* qpTitle = new QLabel("Next in FIFO Claim Queue", qPreviewCard);
    qpTitle->setObjectName("CardTitle");
    dashQueueSummary_ = new QLabel(qPreviewCard);
    dashQueueSummary_->setObjectName("CardMuted");
    dashQueueSummary_->setWordWrap(true);
    auto* gotoClaimsBtn = new QPushButton("View Claims", qPreviewCard);
    gotoClaimsBtn->setProperty("variant", "primary");
    connect(gotoClaimsBtn, &QPushButton::clicked, this, [this]() {
        navigateTo(currentRole_ == "Admin" ? PageIndex::AdminClaims : PageIndex::MyClaims);
    });
    qpLay->addWidget(qpTitle);
    qpLay->addWidget(dashQueueSummary_, 1);
    qpLay->addWidget(gotoClaimsBtn);

    bottomRow->addWidget(actCard, 1);
    bottomRow->addWidget(qPreviewCard);
    lay->addLayout(bottomRow, 1);

    return page;
}

QWidget* MainWindow::buildItemBrowsePage(const QString& typeFilter, ItemTableView& view, bool adminMode) {
    auto* page = new QWidget(this);
    auto* lay = new QVBoxLayout(page);
    lay->setSpacing(12);

    auto* filterCard = new QFrame(page);
    filterCard->setObjectName("Card");
    auto* fLay = new QVBoxLayout(filterCard);
    fLay->setContentsMargins(14, 12, 14, 12);
    fLay->setSpacing(10);

    auto* row1 = new QHBoxLayout();
    view.searchEdit = new QLineEdit(page);
    view.searchEdit->setPlaceholderText("Search by ID, item name, category, location, or description (Linear Search)...");

    view.categoryCombo = new QComboBox(page);
    view.categoryCombo->addItem("All Categories", "All");
    dsa::DynamicArray<std::string> cats = services::CampusService::categories();
    for (int i = 0; i < cats.size(); ++i) {
        const QString c = QString::fromStdString(cats[i]);
        view.categoryCombo->addItem(c, c);
    }

    view.statusCombo = new QComboBox(page);
    view.statusCombo->addItems({"All", "Active", "Claimed", "Returned"});

    view.originCombo = new QComboBox(page);
    view.originCombo->addItems({"All Records", "Sample Only", "User Entered"});

    row1->addWidget(view.searchEdit, 2);
    row1->addWidget(view.categoryCombo);
    row1->addWidget(view.statusCombo);
    row1->addWidget(view.originCombo);

    if (adminMode) {
        auto* addBtn = new QPushButton("+ Add Item", page);
        addBtn->setProperty("variant", "primary");
        connect(addBtn, &QPushButton::clicked, this, [this]() {
            ItemFormDialog dlg("Add New Campus Item", nullptr,
                               QString::fromStdString(service_->generateNextItemId()), this);
            if (dlg.exec() == QDialog::Accepted) {
                Item item = dlg.buildItem();
                item.isSample = false;
                auto res = service_->addItem(item, currentRole_.toStdString(), false);
                showToast(QString::fromStdString(res.message), !res.success);
                refreshAllViews();
            }
        });
        row1->addWidget(addBtn);

        auto* resetBtn = new QPushButton("Reset Demo Data", page);
        resetBtn->setProperty("variant", "warning");
        connect(resetBtn, &QPushButton::clicked, this, [this]() {
            if (QMessageBox::question(this, "Confirm Reset",
                                      "Reset items, claims, and activity back to default campus sample data?") == QMessageBox::Yes) {
                auto res = service_->resetToSampleData();
                showToast(QString::fromStdString(res.message), !res.success);
                refreshAllViews();
            }
        });
        row1->addWidget(resetBtn);
    }
    fLay->addLayout(row1);

    auto* row2 = new QHBoxLayout();
    view.sortAlgoCombo = new QComboBox(page);
    view.sortAlgoCombo->addItems({"Bubble Sort", "Selection Sort"});
    view.sortFieldCombo = new QComboBox(page);
    view.sortFieldCombo->addItems({"Report Date", "Item ID", "Item Name", "Category", "Status"});
    view.sortOrderCombo = new QComboBox(page);
    view.sortOrderCombo->addItems({"Descending", "Ascending"});
    view.metricsLabel = new QLabel(page);
    view.metricsLabel->setObjectName("CardMuted");

    row2->addWidget(new QLabel("Algorithm:", page));
    row2->addWidget(view.sortAlgoCombo);
    row2->addWidget(new QLabel("Sort By:", page));
    row2->addWidget(view.sortFieldCombo);
    row2->addWidget(view.sortOrderCombo);
    row2->addStretch();
    row2->addWidget(view.metricsLabel);
    fLay->addLayout(row2);
    lay->addWidget(filterCard);

    view.table = new QTableWidget(page);
    view.table->setColumnCount(9);
    view.table->setHorizontalHeaderLabels(
        {"ID", "Item Name", "Category", "Location", "Date", "Type", "Status", "Origin", "Actions"});
    view.table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    view.table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    view.table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    view.table->horizontalHeader()->setSectionResizeMode(5, QHeaderView::ResizeToContents);
    view.table->horizontalHeader()->setSectionResizeMode(6, QHeaderView::ResizeToContents);
    view.table->horizontalHeader()->setSectionResizeMode(7, QHeaderView::ResizeToContents);
    view.table->horizontalHeader()->setSectionResizeMode(8, QHeaderView::Fixed);
    view.table->setColumnWidth(8, 210);
    view.table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    view.table->setSelectionBehavior(QAbstractItemView::SelectRows);
    view.table->setAlternatingRowColors(true);
    lay->addWidget(view.table, 1);

    auto triggerRefresh = [this, typeFilter, &view, adminMode]() {
        refreshItemTable(typeFilter, view, adminMode);
    };
    connect(view.searchEdit, &QLineEdit::textChanged, this, triggerRefresh);
    connect(view.categoryCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, triggerRefresh);
    connect(view.statusCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, triggerRefresh);
    connect(view.originCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, triggerRefresh);
    connect(view.sortAlgoCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, triggerRefresh);
    connect(view.sortFieldCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, triggerRefresh);
    connect(view.sortOrderCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, triggerRefresh);

    return page;
}

QWidget* MainWindow::buildReportItemPage(const QString& type, ReportForm& form) {
    auto* page = new QWidget(this);
    auto* lay = new QVBoxLayout(page);
    lay->setSpacing(14);

    auto* card = new QFrame(page);
    card->setObjectName("Card");
    auto* cLay = new QVBoxLayout(card);
    cLay->setContentsMargins(20, 16, 20, 16);
    cLay->setSpacing(12);

    auto* title = new QLabel(QString("Report a %1 Campus Item").arg(type), card);
    title->setObjectName("CardTitle");
    cLay->addWidget(title);

    auto* grid = new QGridLayout();
    grid->setSpacing(10);

    form.idEdit = new QLineEdit(card);
    form.nameEdit = new QLineEdit(card);
    form.nameEdit->setPlaceholderText(type == "Lost" ? "e.g., Dell XPS 13 Laptop" : "e.g., Silver Laptop");
    form.categoryCombo = new QComboBox(card);
    dsa::DynamicArray<std::string> cats = services::CampusService::categories();
    for (int i = 0; i < cats.size(); ++i) {
        form.categoryCombo->addItem(QString::fromStdString(cats[i]));
    }
    form.locationEdit = new QLineEdit(card);
    form.locationEdit->setPlaceholderText("e.g., Central Library 2nd Floor");
    form.dateEdit = new QLineEdit(card);
    form.dateEdit->setText(QString::fromStdString(services::CampusService::currentDateStr()));
    form.reporterEdit = new QLineEdit(card);
    form.reporterEdit->setPlaceholderText("Full Name");
    form.contactEdit = new QLineEdit(card);
    form.contactEdit->setPlaceholderText("Campus Email or Phone");
    form.descEdit = new QPlainTextEdit(card);
    form.descEdit->setPlaceholderText("Color, brand, stickers, unique identifiers (used by Rule-Based Smart Matching)...");
    form.descEdit->setMinimumHeight(82);
    form.descEdit->setMaximumHeight(82);
    form.insertHeadCheck = new QCheckBox("Insert at Beginning (Head) of Singly Linked List instead of End", card);

    grid->addWidget(new QLabel("Item ID *:", card), 0, 0);
    grid->addWidget(form.idEdit, 0, 1);
    grid->addWidget(new QLabel("Category *:", card), 0, 2);
    grid->addWidget(form.categoryCombo, 0, 3);

    grid->addWidget(new QLabel("Item Name *:", card), 1, 0);
    grid->addWidget(form.nameEdit, 1, 1);
    grid->addWidget(new QLabel("Campus Location *:", card), 1, 2);
    grid->addWidget(form.locationEdit, 1, 3);

    grid->addWidget(new QLabel("Report Date (YYYY-MM-DD) *:", card), 2, 0);
    grid->addWidget(form.dateEdit, 2, 1);
    grid->addWidget(new QLabel("Reporter Name *:", card), 2, 2);
    grid->addWidget(form.reporterEdit, 2, 3);

    grid->addWidget(new QLabel("Contact Info *:", card), 3, 0);
    grid->addWidget(form.contactEdit, 3, 1);
    grid->addWidget(form.insertHeadCheck, 3, 2, 1, 2);

    grid->addWidget(new QLabel("Description:", card), 4, 0);
    grid->addWidget(form.descEdit, 4, 1, 1, 3);
    cLay->addLayout(grid);

    auto* submitRow = new QHBoxLayout();
    auto* previewMatchBtn = new QPushButton("Preview Rule-Based Smart Matches", card);
    previewMatchBtn->setProperty("variant", "accent");
    auto* submitBtn = new QPushButton(QString("Submit %1 Report").arg(type), card);
    submitBtn->setProperty("variant", type == "Lost" ? "danger" : "success");
    submitRow->addWidget(previewMatchBtn);
    submitRow->addStretch();
    submitRow->addWidget(submitBtn);
    cLay->addLayout(submitRow);
    lay->addWidget(card);

    // Smart Match Output Panel
    auto* matchCard = new QFrame(page);
    matchCard->setObjectName("Card");
    auto* mLay = new QVBoxLayout(matchCard);
    mLay->setContentsMargins(18, 14, 18, 14);
    form.matchBanner = new QLabel(
        QString("Rule-Based Smart Matching (Deterministic Rules — Not AI/ML): Submit or preview to compare against %1 items.")
            .arg(type == "Lost" ? "Found" : "Lost"),
        matchCard);
    form.matchBanner->setObjectName("CardTitle");
    form.matchBanner->setWordWrap(true);
    mLay->addWidget(form.matchBanner);

    form.matchTable = new QTableWidget(matchCard);
    form.matchTable->setColumnCount(6);
    form.matchTable->setHorizontalHeaderLabels({"Match Score", "Candidate ID", "Item Name", "Location", "Match Reasons", "Action"});
    form.matchTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    form.matchTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    form.matchTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    form.matchTable->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Fixed);
    form.matchTable->setColumnWidth(5, 96);
    form.matchTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    form.matchTable->setAlternatingRowColors(true);
    mLay->addWidget(form.matchTable, 1);
    lay->addWidget(matchCard, 1);

    connect(previewMatchBtn, &QPushButton::clicked, this, [this, type, &form]() {
        Item draft{
            form.idEdit->text().trimmed().toStdString(),
            form.nameEdit->text().trimmed().toStdString(),
            form.categoryCombo->currentText().toStdString(),
            form.descEdit->toPlainText().trimmed().toStdString(),
            form.locationEdit->text().trimmed().toStdString(),
            form.dateEdit->text().trimmed().toStdString(),
            type.toStdString(),
            "Active",
            form.reporterEdit->text().trimmed().toStdString(),
            form.contactEdit->text().trimmed().toStdString(),
            false
        };
        auto matches = service_->findSmartMatches(draft, 10);
        populateMatchTable(form.matchTable, matches);
        form.matchBanner->setText(
            QString("Rule-Based Smart Matching Preview: %1 potential match(es) found.")
                .arg(matches.size()));
    });

    connect(submitBtn, &QPushButton::clicked, this, [this, type, &form]() {
        submitReportForm(type, form);
    });

    return page;
}

QWidget* MainWindow::buildItemDetailsPage() {
    auto* page = new QWidget(this);
    auto* lay = new QVBoxLayout(page);
    lay->setSpacing(14);

    auto* topRow = new QHBoxLayout();
    auto* backBtn = new QPushButton("<- Back", page);
    connect(backBtn, &QPushButton::clicked, this, [this]() { navigateTo(previousPage_); });
    detailClaimBtn_ = new QPushButton("Submit Claim for This Item", page);
    detailClaimBtn_->setProperty("variant", "accent");
    detailEditBtn_ = new QPushButton("Edit Item", page);
    detailEditBtn_->setProperty("variant", "primary");
    detailDeleteBtn_ = new QPushButton("Delete Item", page);
    detailDeleteBtn_->setProperty("variant", "danger");

    topRow->addWidget(backBtn);
    topRow->addStretch();
    topRow->addWidget(detailClaimBtn_);
    topRow->addWidget(detailEditBtn_);
    topRow->addWidget(detailDeleteBtn_);
    lay->addLayout(topRow);

    auto* infoCard = new QFrame(page);
    infoCard->setObjectName("Card");
    auto* iLay = new QVBoxLayout(infoCard);
    iLay->setContentsMargins(22, 18, 22, 18);
    iLay->setSpacing(10);

    detailTitle_ = new QLabel(infoCard);
    detailTitle_->setStyleSheet("font-size: 20px; font-weight: 700; color: #F8FAFC; background: transparent;");
    detailMeta_ = new QLabel(infoCard);
    detailMeta_->setObjectName("CardMuted");
    detailMeta_->setWordWrap(true);
    detailDesc_ = new QPlainTextEdit(infoCard);
    detailDesc_->setReadOnly(true);
    detailDesc_->setMinimumHeight(64);
    detailDesc_->setMaximumHeight(110);

    iLay->addWidget(detailTitle_);
    iLay->addWidget(detailMeta_);
    iLay->addWidget(detailDesc_);
    lay->addWidget(infoCard);

    auto* matchCard = new QFrame(page);
    matchCard->setObjectName("Card");
    auto* mLay = new QVBoxLayout(matchCard);
    mLay->setContentsMargins(18, 14, 18, 14);
    auto* mTitle = new QLabel("Rule-Based Smart Matches for This Item", matchCard);
    mTitle->setObjectName("CardTitle");
    mLay->addWidget(mTitle);

    detailMatchesTable_ = new QTableWidget(matchCard);
    detailMatchesTable_->setColumnCount(6);
    detailMatchesTable_->setHorizontalHeaderLabels({"Score", "Candidate ID", "Item Name", "Location", "Rule Reasons", "Action"});
    detailMatchesTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    detailMatchesTable_->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Fixed);
    detailMatchesTable_->setColumnWidth(5, 96);
    detailMatchesTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    mLay->addWidget(detailMatchesTable_, 1);
    lay->addWidget(matchCard, 1);

    connect(detailClaimBtn_, &QPushButton::clicked, this, [this]() { startClaimForItem(selectedItemId_); });
    connect(detailEditBtn_, &QPushButton::clicked, this, [this]() { openEditItemDialog(selectedItemId_); });
    connect(detailDeleteBtn_, &QPushButton::clicked, this, [this]() { confirmDeleteItem(selectedItemId_); });

    return page;
}

QWidget* MainWindow::buildSearchMatchesPage() {
    auto* page = new QWidget(this);
    auto* lay = new QVBoxLayout(page);
    lay->setSpacing(14);

    // Part A: Linear Search vs BST Search
    auto* searchCard = new QFrame(page);
    searchCard->setObjectName("Card");
    auto* sLay = new QVBoxLayout(searchCard);
    sLay->setContentsMargins(18, 14, 18, 14);
    auto* sTitle = new QLabel("Exact Item ID Lookup: Linear Search vs BST Search", searchCard);
    sTitle->setObjectName("CardTitle");
    sLay->addWidget(sTitle);

    auto* sRow = new QHBoxLayout();
    smIdSearchEdit_ = new QLineEdit(searchCard);
    smIdSearchEdit_->setPlaceholderText("Enter exact Item ID (e.g., ITM-1007)...");
    auto* runLookupBtn = new QPushButton("Search with Linear && BST", searchCard);
    runLookupBtn->setProperty("variant", "accent");
    auto* viewFoundBtn = new QPushButton("View Details", searchCard);
    sRow->addWidget(smIdSearchEdit_, 1);
    sRow->addWidget(runLookupBtn);
    sRow->addWidget(viewFoundBtn);
    sLay->addLayout(sRow);

    smIdResultLabel_ = new QLabel("Run a lookup to compare exact key comparisons between O(n) Linear Search and O(h) BST Search.", searchCard);
    smIdResultLabel_->setObjectName("CardMuted");
    smIdResultLabel_->setWordWrap(true);
    sLay->addWidget(smIdResultLabel_);
    lay->addWidget(searchCard);

    // Part B: Rule-Based Smart Matching
    auto* matchCard = new QFrame(page);
    matchCard->setObjectName("Card");
    auto* mLay = new QVBoxLayout(matchCard);
    mLay->setContentsMargins(18, 14, 18, 14);
    auto* mTitle = new QLabel("Rule-Based Smart Matching (Name + Category + Keywords + Location + Date)", matchCard);
    mTitle->setObjectName("CardTitle");
    mLay->addWidget(mTitle);

    auto* mRow = new QHBoxLayout();
    smItemSelector_ = new QComboBox(matchCard);
    auto* runMatchBtn = new QPushButton("Find Smart Matches", matchCard);
    runMatchBtn->setProperty("variant", "primary");
    mRow->addWidget(new QLabel("Select Target Item:", matchCard));
    mRow->addWidget(smItemSelector_, 1);
    mRow->addWidget(runMatchBtn);
    mLay->addLayout(mRow);

    smMatchTable_ = new QTableWidget(matchCard);
    smMatchTable_->setColumnCount(6);
    smMatchTable_->setHorizontalHeaderLabels({"Score", "Candidate ID", "Item Name", "Location", "Match Reasons", "Action"});
    smMatchTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    smMatchTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    smMatchTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    smMatchTable_->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Fixed);
    smMatchTable_->setColumnWidth(5, 96);
    smMatchTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    smMatchTable_->setAlternatingRowColors(true);
    mLay->addWidget(smMatchTable_, 1);
    lay->addWidget(matchCard, 1);

    connect(runLookupBtn, &QPushButton::clicked, this, [this]() {
        const std::string id = smIdSearchEdit_->text().trimmed().toStdString();
        if (id.empty()) {
            showToast("Enter an Item ID to search.", true);
            return;
        }
        int linComp = 0;
        int bstComp = 0;
        Item found;
        const bool ok = service_->compareIdSearch(id, linComp, bstComp, found);
        if (ok) {
            smIdResultLabel_->setText(
                QString("FOUND %1 — '%2' (%3, %4, %5)\nLinear Search comparisons: %6  |  BST Search comparisons: %7")
                    .arg(QString::fromStdString(found.id),
                         QString::fromStdString(found.name),
                         QString::fromStdString(found.category),
                         QString::fromStdString(found.type),
                         QString::fromStdString(found.status))
                    .arg(linComp)
                    .arg(bstComp));
        } else {
            smIdResultLabel_->setText(
                QString("Item '%1' not found. Linear Search: %2 comparisons | BST Search: %3 comparisons.")
                    .arg(QString::fromStdString(id))
                    .arg(linComp)
                    .arg(bstComp));
        }
    });

    connect(viewFoundBtn, &QPushButton::clicked, this, [this]() {
        const QString id = smIdSearchEdit_->text().trimmed();
        if (service_->findItemById(id.toStdString()) == nullptr) {
            showToast("Item ID not found.", true);
            return;
        }
        openItemDetails(id);
    });

    auto executeMatch = [this]() {
        const QString targetId = smItemSelector_->currentData().toString();
        if (targetId.isEmpty()) return;
        const Item* item = service_->findItemById(targetId.toStdString());
        if (!item) return;
        auto matches = service_->findSmartMatches(*item, 10);
        populateMatchTable(smMatchTable_, matches);
    };
    connect(runMatchBtn, &QPushButton::clicked, this, executeMatch);
    connect(smItemSelector_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, executeMatch);

    return page;
}

QWidget* MainWindow::buildSubmitClaimPage() {
    auto* page = new QWidget(this);
    auto* lay = new QVBoxLayout(page);

    auto* card = new QFrame(page);
    card->setObjectName("Card");
    auto* cLay = new QVBoxLayout(card);
    cLay->setContentsMargins(24, 20, 24, 20);
    cLay->setSpacing(12);

    auto* title = new QLabel("Submit Ownership Claim (Enqueued into FIFO Queue)", card);
    title->setObjectName("CardTitle");
    auto* sub = new QLabel("Claims are processed strictly in First-In, First-Out order by campus administrators.", card);
    sub->setObjectName("CardMuted");
    cLay->addWidget(title);
    cLay->addWidget(sub);

    auto* form = new QFormLayout();
    form->setSpacing(10);

    claimItemCombo_ = new QComboBox(card);
    claimIdEdit_ = new QLineEdit(card);
    claimNameEdit_ = new QLineEdit(card);
    claimNameEdit_->setPlaceholderText("Your full name");
    claimStudentIdEdit_ = new QLineEdit(card);
    claimStudentIdEdit_->setPlaceholderText("e.g., CS-2023-067");
    claimContactEdit_ = new QLineEdit(card);
    claimContactEdit_->setPlaceholderText("e.g., student@campus.edu");
    claimDateEdit_ = new QLineEdit(card);
    claimDateEdit_->setText(QString::fromStdString(services::CampusService::currentDateStr()));
    claimProofEdit_ = new QPlainTextEdit(card);
    claimProofEdit_->setPlaceholderText("Describe hidden details, serial number, wallpaper, stickers, or contents proving ownership...");
    claimProofEdit_->setMinimumHeight(100);

    form->addRow("Found Item *:", claimItemCombo_);
    form->addRow("Claim ID *:", claimIdEdit_);
    form->addRow("Claimant Name *:", claimNameEdit_);
    form->addRow("Student ID / Roll No *:", claimStudentIdEdit_);
    form->addRow("Contact Email / Phone *:", claimContactEdit_);
    form->addRow("Submit Date (YYYY-MM-DD) *:", claimDateEdit_);
    form->addRow("Ownership Proof *:", claimProofEdit_);
    cLay->addLayout(form);

    auto* submitBtn = new QPushButton("Submit Claim to FIFO Queue", card);
    submitBtn->setProperty("variant", "accent");
    submitBtn->setMinimumHeight(40);
    connect(submitBtn, &QPushButton::clicked, this, [this]() {
        if (claimItemCombo_->count() == 0) {
            showToast("No active Found items available to claim.", true);
            return;
        }
        Claim c;
        c.claimId = claimIdEdit_->text().trimmed().toStdString();
        c.itemId = claimItemCombo_->currentData().toString().toStdString();
        c.claimantName = claimNameEdit_->text().trimmed().toStdString();
        c.claimantId = claimStudentIdEdit_->text().trimmed().toStdString();
        c.contact = claimContactEdit_->text().trimmed().toStdString();
        c.submitDate = claimDateEdit_->text().trimmed().toStdString();
        c.proofDescription = claimProofEdit_->toPlainText().trimmed().toStdString();
        c.isSample = false;

        auto res = service_->submitClaim(c);
        showToast(QString::fromStdString(res.message), !res.success);
        if (res.success) {
            claimProofEdit_->clear();
            refreshAllViews();
            navigateTo(PageIndex::MyClaims);
        }
    });
    cLay->addWidget(submitBtn);

    lay->addWidget(card);
    lay->addStretch();
    return page;
}

QWidget* MainWindow::buildMyClaimsPage() {
    auto* page = new QWidget(this);
    auto* lay = new QVBoxLayout(page);
    lay->setSpacing(12);

    auto* topRow = new QHBoxLayout();
    myClaimsFilterEdit_ = new QLineEdit(page);
    myClaimsFilterEdit_->setPlaceholderText("Filter claims by Claim ID, Item ID, Claimant Name, or Student ID...");
    auto* newClaimBtn = new QPushButton("+ New Claim", page);
    newClaimBtn->setProperty("variant", "accent");
    connect(newClaimBtn, &QPushButton::clicked, this, [this]() { navigateTo(PageIndex::SubmitClaim); });
    connect(myClaimsFilterEdit_, &QLineEdit::textChanged, this, &MainWindow::refreshMyClaimsPage);
    topRow->addWidget(myClaimsFilterEdit_, 1);
    topRow->addWidget(newClaimBtn);
    lay->addLayout(topRow);

    myClaimsTable_ = new QTableWidget(page);
    myClaimsTable_->setColumnCount(8);
    myClaimsTable_->setHorizontalHeaderLabels(
        {"Claim ID", "Item ID", "Claimant", "Student ID", "Date", "Status", "FIFO Queue Pos", "Admin Note"});
    myClaimsTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    myClaimsTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    myClaimsTable_->setAlternatingRowColors(true);
    lay->addWidget(myClaimsTable_, 1);

    return page;
}

QWidget* MainWindow::buildAdminClaimsPage() {
    auto* page = new QWidget(this);
    auto* lay = new QVBoxLayout(page);
    lay->setSpacing(14);

    // Front of FIFO Queue Review Card
    auto* frontCard = new QFrame(page);
    frontCard->setObjectName("HeroCard");
    auto* fLay = new QVBoxLayout(frontCard);
    fLay->setContentsMargins(20, 16, 20, 16);
    fLay->setSpacing(10);

    auto* fTitle = new QLabel("Next Claim in FIFO Queue (Front / Peek)", frontCard);
    fTitle->setObjectName("CardTitle");
    adminQueueFrontLabel_ = new QLabel(frontCard);
    adminQueueFrontLabel_->setWordWrap(true);
    adminQueueFrontLabel_->setStyleSheet("color: #E2E8F0; background: transparent;");

    auto* actionRow = new QHBoxLayout();
    adminNoteEdit_ = new QLineEdit(frontCard);
    adminNoteEdit_->setPlaceholderText("Optional admin verification note...");
    adminApproveBtn_ = new QPushButton("Approve Front Claim (FIFO Dequeue)", frontCard);
    adminApproveBtn_->setProperty("variant", "success");
    adminRejectBtn_ = new QPushButton("Reject Front Claim (FIFO Dequeue)", frontCard);
    adminRejectBtn_->setProperty("variant", "danger");

    actionRow->addWidget(adminNoteEdit_, 1);
    actionRow->addWidget(adminApproveBtn_);
    actionRow->addWidget(adminRejectBtn_);
    fLay->addWidget(fTitle);
    fLay->addWidget(adminQueueFrontLabel_);
    fLay->addLayout(actionRow);
    lay->addWidget(frontCard);

    connect(adminApproveBtn_, &QPushButton::clicked, this, [this]() {
        Claim front;
        if (!service_->peekNextPendingClaim(front)) {
            showToast("Pending claims queue is empty.", true);
            return;
        }
        ClaimDecisionDialog dlg(true, QString::fromStdString(front.claimId),
                                QString::fromStdString(front.itemId), this);
        if (dlg.exec() == QDialog::Accepted) {
            const QString note = dlg.adminNote().isEmpty() ? adminNoteEdit_->text().trimmed() : dlg.adminNote();
            auto res = service_->processNextClaim(true, note.toStdString(), currentRole_.toStdString());
            showToast(QString::fromStdString(res.message), !res.success);
            adminNoteEdit_->clear();
            refreshAllViews();
        }
    });

    connect(adminRejectBtn_, &QPushButton::clicked, this, [this]() {
        Claim front;
        if (!service_->peekNextPendingClaim(front)) {
            showToast("Pending claims queue is empty.", true);
            return;
        }
        ClaimDecisionDialog dlg(false, QString::fromStdString(front.claimId),
                                QString::fromStdString(front.itemId), this);
        if (dlg.exec() == QDialog::Accepted) {
            const QString note = dlg.adminNote().isEmpty() ? adminNoteEdit_->text().trimmed() : dlg.adminNote();
            auto res = service_->processNextClaim(false, note.toStdString(), currentRole_.toStdString());
            showToast(QString::fromStdString(res.message), !res.success);
            adminNoteEdit_->clear();
            refreshAllViews();
        }
    });

    // Pending FIFO Queue Table
    auto* pendingTitle = new QLabel("Pending Claims Queue (FIFO Order)", page);
    pendingTitle->setObjectName("CardTitle");
    lay->addWidget(pendingTitle);

    adminPendingTable_ = new QTableWidget(page);
    adminPendingTable_->setColumnCount(6);
    adminPendingTable_->setHorizontalHeaderLabels({"Queue Order", "Claim ID", "Item ID", "Claimant", "Submitted", "Ownership Proof"});
    adminPendingTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    adminPendingTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    adminPendingTable_->setMaximumHeight(185);
    lay->addWidget(adminPendingTable_);

    // Full History + Mark Returned
    auto* histTitle = new QLabel("All Claim Records & Return Handover", page);
    histTitle->setObjectName("CardTitle");
    lay->addWidget(histTitle);

    adminHistoryTable_ = new QTableWidget(page);
    adminHistoryTable_->setColumnCount(7);
    adminHistoryTable_->setHorizontalHeaderLabels({"Claim ID", "Item ID", "Claimant", "Date", "Status", "Admin Note", "Action"});
    adminHistoryTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    adminHistoryTable_->horizontalHeader()->setSectionResizeMode(6, QHeaderView::Fixed);
    adminHistoryTable_->setColumnWidth(6, 144);
    adminHistoryTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    adminHistoryTable_->setAlternatingRowColors(true);
    lay->addWidget(adminHistoryTable_, 1);

    return page;
}

QWidget* MainWindow::buildActivityUndoPage() {
    auto* page = new QWidget(this);
    auto* lay = new QVBoxLayout(page);
    lay->setSpacing(12);

    auto* topCard = new QFrame(page);
    topCard->setObjectName("Card");
    auto* tLay = new QHBoxLayout(topCard);
    tLay->setContentsMargins(18, 14, 18, 14);

    undoTopLabel_ = new QLabel(topCard);
    undoTopLabel_->setWordWrap(true);
    auto* peekBtn = new QPushButton("Peek Top", topCard);
    undoBtn_ = new QPushButton("Undo Last Supported Item Action (Pop)", topCard);
    undoBtn_->setProperty("variant", "warning");

    connect(peekBtn, &QPushButton::clicked, this, [this]() {
        ActionRecord top;
        if (!service_->peekTopActivity(top)) {
            showToast("Activity stack is empty.", true);
            return;
        }
        showToast(QString("Stack TOP: %1 [%2]").arg(
            QString::fromStdString(top.description),
            top.undoable ? "Undoable" : "Audit Only"), false, true);
    });

    connect(undoBtn_, &QPushButton::clicked, this, [this]() {
        auto res = service_->undoLastAction();
        showToast(QString::fromStdString(res.message), !res.success);
        refreshAllViews();
    });

    tLay->addWidget(undoTopLabel_, 1);
    tLay->addWidget(peekBtn);
    tLay->addWidget(undoBtn_);
    lay->addWidget(topCard);

    activityTable_ = new QTableWidget(page);
    activityTable_->setColumnCount(6);
    activityTable_->setHorizontalHeaderLabels({"Stack Position", "Action Type", "Actor", "Timestamp", "Undo Support", "Description"});
    activityTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    activityTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    activityTable_->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    activityTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    activityTable_->setAlternatingRowColors(true);
    lay->addWidget(activityTable_, 1);

    return page;
}

QWidget* MainWindow::buildStatsAboutPage() {
    auto* page = new QWidget(this);
    auto* lay = new QVBoxLayout(page);
    lay->setSpacing(14);

    auto* statsCard = new QFrame(page);
    statsCard->setObjectName("Card");
    auto* sLay = new QVBoxLayout(statsCard);
    sLay->setContentsMargins(18, 14, 18, 14);
    auto* sTitle = new QLabel("Live Campus Statistics & Repository Summary", statsCard);
    sTitle->setObjectName("CardTitle");
    statsOverviewLabel_ = new QLabel(statsCard);
    statsOverviewLabel_->setWordWrap(true);
    statsOverviewLabel_->setStyleSheet("color: #E2E8F0; line-height: 1.5; background: transparent;");
    sLay->addWidget(sTitle);
    sLay->addWidget(statsOverviewLabel_);

    statsCategoryTable_ = new QTableWidget(statsCard);
    statsCategoryTable_->setColumnCount(4);
    statsCategoryTable_->setHorizontalHeaderLabels({"Category", "Lost", "Found", "Total"});
    statsCategoryTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    statsCategoryTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    statsCategoryTable_->setMaximumHeight(220);
    sLay->addWidget(statsCategoryTable_);
    lay->addWidget(statsCard);

    auto* aboutCard = new QFrame(page);
    aboutCard->setObjectName("Card");
    auto* aLay = new QVBoxLayout(aboutCard);
    aLay->setContentsMargins(18, 14, 18, 14);
    auto* aTitle = new QLabel("About & DSA Architecture Mapping", aboutCard);
    aTitle->setObjectName("CardTitle");
    auto* aBody = new QLabel(
        "• Singly Linked List: Primary authoritative repository of all Lost & Found item records.\n"
        "• Dynamic Array: Manual heap-backed resizable array for table snapshots, sorting, and DSA Lab.\n"
        "• Stack (LIFO): Activity history and reversible Undo for Add, Update, and Delete Item actions.\n"
        "• Queue (FIFO): Fair first-come, first-served queue for pending student ownership claims.\n"
        "• Binary Search Tree (BST): Secondary Item ID index supporting O(h) search, 3 delete cases, and traversals.\n"
        "• AVL Tree: Self-balancing Item ID tree demonstrating LL, RR, LR, and RL rotations.\n"
        "• Searching & Sorting: Manual Linear Search, BST Search, Bubble Sort, and Selection Sort.\n"
        "• Persistence: RFC-4180 CSV files stored locally under data/ (items.csv, claims.csv, activity.csv).",
        aboutCard);
    aBody->setObjectName("CardMuted");
    aBody->setWordWrap(true);
    aLay->addWidget(aTitle);
    aLay->addWidget(aBody);
    lay->addWidget(aboutCard, 1);

    return page;
}

void MainWindow::loginAs(const QString& role, const QString& username) {
    currentRole_ = role;
    currentUser_ = username;
    roleBadgeLabel_->setText(QString("%1 (%2)").arg(role, username));
    roleBadgeLabel_->setProperty("role", role);
    roleBadgeLabel_->style()->unpolish(roleBadgeLabel_);
    roleBadgeLabel_->style()->polish(roleBadgeLabel_);

    const bool isAdmin = (role == "Admin");
    adminSectionLabel_->setVisible(isAdmin);
    navAdminClaims_->setVisible(isAdmin);
    navAdminItems_->setVisible(isAdmin);

    refreshAllViews();
    navigateTo(PageIndex::Dashboard);
    showToast(QString("Signed in as %1 (%2).").arg(username, role), false, true);
}

void MainWindow::navigateTo(PageIndex page) {
    const bool loggedIn = !currentRole_.isEmpty();
    sidebar_->setVisible(loggedIn && page != PageIndex::Login);
    topBar_->setVisible(loggedIn && page != PageIndex::Login);

    if (page != PageIndex::ItemDetails && page != PageIndex::Login) {
        previousPage_ = page;
    }

    stack_->setCurrentIndex(static_cast<int>(page));
    updateActiveNav(page);

    struct HeaderMeta { const char* title; const char* sub; };
    static const HeaderMeta meta[] = {
        {"Welcome", "Sign in to continue"},
        {"Campus Dashboard", "Live repository totals, FIFO claim queue status, and recent activity"},
        {"Lost Items", "Browse, search, filter, and sort reported lost belongings"},
        {"Found Items", "Browse recovered campus items and submit ownership claims"},
        {"Report Lost Item", "Submit a lost report and inspect Rule-Based Smart Matches"},
        {"Report Found Item", "Log a recovered item and match against open lost reports"},
        {"Item Details", "Complete item metadata and smart candidate matches"},
        {"Search & Smart Matches", "Compare Linear vs BST search and run Rule-Based Smart Matching"},
        {"Submit Claim", "Submit ownership proof into the Admin FIFO claim queue"},
        {"My Claims", "Track claim status, FIFO queue position, and administrator notes"},
        {"Admin Claim Queue (FIFO)", "Review and approve/reject pending claims in strict FIFO order"},
        {"Item Management", "Add, update, delete, and manage all campus item records"},
        {"Activity & Undo Stack", "Inspect LIFO activity stack and undo supported item operations"},
        {"Interactive DSA Lab", "Live exploration of Array, Linked List, Stack, Queue, BST, AVL, Search & Sort"},
        {"Statistics & About", "Campus analytics, sample vs user metrics, and DSA architecture"}
    };
    const int idx = static_cast<int>(page);
    if (idx >= 0 && idx < 15) {
        pageTitleLabel_->setText(meta[idx].title);
        pageSubtitleLabel_->setText(meta[idx].sub);
    }

    if (page == PageIndex::ReportLost) {
        reportLostForm_.idEdit->setText(QString::fromStdString(service_->generateNextItemId()));
    } else if (page == PageIndex::ReportFound) {
        reportFoundForm_.idEdit->setText(QString::fromStdString(service_->generateNextItemId()));
    } else if (page == PageIndex::SubmitClaim) {
        claimIdEdit_->setText(QString::fromStdString(service_->generateNextClaimId()));
    }

    refreshAllViews();
}

void MainWindow::updateActiveNav(PageIndex page) {
    auto setAct = [](QPushButton* btn, bool act) {
        if (!btn) return;
        btn->setProperty("active", act);
        btn->style()->unpolish(btn);
        btn->style()->polish(btn);
    };
    setAct(navDashboard_, page == PageIndex::Dashboard);
    setAct(navLost_, page == PageIndex::LostItems);
    setAct(navFound_, page == PageIndex::FoundItems);
    setAct(navReportLost_, page == PageIndex::ReportLost);
    setAct(navReportFound_, page == PageIndex::ReportFound);
    setAct(navSearchMatch_, page == PageIndex::SearchMatches);
    setAct(navSubmitClaim_, page == PageIndex::SubmitClaim);
    setAct(navMyClaims_, page == PageIndex::MyClaims);
    setAct(navAdminClaims_, page == PageIndex::AdminClaims);
    setAct(navAdminItems_, page == PageIndex::AdminItems);
    setAct(navActivity_, page == PageIndex::ActivityUndo);
    setAct(navDsaLab_, page == PageIndex::DsaLab);
    setAct(navStats_, page == PageIndex::StatsAbout);
}

void MainWindow::showToast(const QString& message, bool isError, bool isInfo) {
    toastLabel_->setText(message);
    QString kind = "success";
    if (isError) kind = "error";
    else if (isInfo) kind = "info";
    toastBanner_->setProperty("kind", kind);
    toastBanner_->style()->unpolish(toastBanner_);
    toastBanner_->style()->polish(toastBanner_);
    toastBanner_->show();
    toastTimer_->start(5000);
}

void MainWindow::refreshAllViews() {
    refreshDashboard();
    refreshItemTable("Lost", lostView_, false);
    refreshItemTable("Found", foundView_, false);
    refreshItemTable("All", adminItemsView_, true);
    refreshItemDetails();
    refreshSearchMatchesPage();
    refreshSubmitClaimPage();
    refreshMyClaimsPage();
    refreshAdminClaimsPage();
    refreshActivityPage();
    refreshStatsPage();
    if (dsaLab_) {
        dsaLab_->refreshFromService();
    }
}

void MainWindow::refreshDashboard() {
    const services::DashboardStats s = service_->getDashboardStats();
    dashLostVal_->setText(QString::number(s.totalLost));
    dashFoundVal_->setText(QString::number(s.totalFound));
    dashPendingVal_->setText(QString::number(s.pendingClaims));
    dashReturnedVal_->setText(QString::number(s.returnedItems));

    dsa::DynamicArray<ActionRecord> hist = service_->getActivityHistory();
    const int showCount = std::min(6, hist.size());
    dashActivityTable_->setRowCount(showCount);
    for (int i = 0; i < showCount; ++i) {
        dashActivityTable_->setItem(i, 0, new QTableWidgetItem(QString::fromStdString(hist[i].timestamp)));
        dashActivityTable_->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(hist[i].actor)));
        dashActivityTable_->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(hist[i].description)));
    }

    Claim nextClaim;
    if (service_->peekNextPendingClaim(nextClaim)) {
        dashQueueSummary_->setText(
            QString("Queue Size: %1 pending\n\nFront Claim: %2\nTarget Item: %3\nClaimant: %4 (%5)\nSubmitted: %6")
                .arg(s.pendingClaims)
                .arg(QString::fromStdString(nextClaim.claimId),
                     QString::fromStdString(nextClaim.itemId),
                     QString::fromStdString(nextClaim.claimantName),
                     QString::fromStdString(nextClaim.claimantId),
                     QString::fromStdString(nextClaim.submitDate)));
    } else {
        dashQueueSummary_->setText("Pending FIFO queue is currently empty.\nAll submitted claims have been processed.");
    }
}

void MainWindow::refreshItemTable(const QString& typeFilter, ItemTableView& view, bool adminMode) {
    if (!view.table) return;

    dsa::SortField field = dsa::SortField::ByDate;
    switch (view.sortFieldCombo->currentIndex()) {
        case 0: field = dsa::SortField::ByDate; break;
        case 1: field = dsa::SortField::ById; break;
        case 2: field = dsa::SortField::ByName; break;
        case 3: field = dsa::SortField::ByCategory; break;
        case 4: field = dsa::SortField::ByStatus; break;
    }
    const bool ascending = (view.sortOrderCombo->currentIndex() == 1);
    const dsa::SortAlgorithm algo = (view.sortAlgoCombo->currentIndex() == 0)
                                        ? dsa::SortAlgorithm::BubbleSort
                                        : dsa::SortAlgorithm::SelectionSort;

    int searchComp = 0;
    int sortComp = 0;
    int sortSwaps = 0;
    dsa::DynamicArray<Item> rows = service_->filterAndSortItems(
        typeFilter.toStdString(),
        view.categoryCombo->currentData().toString().toStdString(),
        view.statusCombo->currentText().toStdString(),
        view.originCombo->currentText().toStdString(),
        view.searchEdit->text().trimmed().toStdString(),
        field,
        ascending,
        algo,
        searchComp,
        sortComp,
        sortSwaps);

    view.metricsLabel->setText(
        QString("%1 item(s) | Search Comps: %2 | Sort Comps: %3 | Swaps: %4")
            .arg(rows.size()).arg(searchComp).arg(sortComp).arg(sortSwaps));

    view.table->clearContents();
    view.table->setRowCount(0);
    view.table->verticalHeader()->setDefaultSectionSize(44);
    view.table->setRowCount(rows.size());
    const bool isAdmin = (currentRole_ == "Admin");

    for (int i = 0; i < rows.size(); ++i) {
        const Item& item = rows[i];
        const QString itemId = QString::fromStdString(item.id);
        view.table->setItem(i, 0, new QTableWidgetItem(itemId));
        view.table->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(item.name)));
        view.table->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(item.category)));
        view.table->setItem(i, 3, new QTableWidgetItem(QString::fromStdString(item.location)));
        view.table->setItem(i, 4, new QTableWidgetItem(QString::fromStdString(item.reportDate)));
        auto* typeCell = new QTableWidgetItem(QString::fromStdString(item.type));
        typeCell->setForeground(QColor(item.type == "Lost" ? "#F43F5E" : "#10B981"));
        view.table->setItem(i, 5, typeCell);
        view.table->setItem(i, 6, makeStatusCell(item.status));

        auto* originCell = new QTableWidgetItem(item.isSample ? "Sample" : "User");
        originCell->setForeground(QColor(item.isSample ? "#94A3B8" : "#22D3EE"));
        view.table->setItem(i, 7, originCell);

        auto* actionWrap = new QWidget();
        auto* aLay = new QHBoxLayout(actionWrap);
        aLay->setContentsMargins(4, 4, 4, 4);
        aLay->setSpacing(6);

        auto* viewBtn = new QPushButton("View", actionWrap);
        viewBtn->setProperty("variant", "primary");
        connect(viewBtn, &QPushButton::clicked, this, [this, itemId]() { openItemDetails(itemId); });
        aLay->addWidget(viewBtn);

        if (item.type == "Found" && item.status == "Active" && !adminMode) {
            auto* claimBtn = new QPushButton("Claim", actionWrap);
            claimBtn->setProperty("variant", "accent");
            connect(claimBtn, &QPushButton::clicked, this, [this, itemId]() { startClaimForItem(itemId); });
            aLay->addWidget(claimBtn);
        }

        if (isAdmin || adminMode) {
            auto* editBtn = new QPushButton("Edit", actionWrap);
            connect(editBtn, &QPushButton::clicked, this, [this, itemId]() { openEditItemDialog(itemId); });
            auto* delBtn = new QPushButton("Delete", actionWrap);
            delBtn->setProperty("variant", "danger");
            connect(delBtn, &QPushButton::clicked, this, [this, itemId]() { confirmDeleteItem(itemId); });
            aLay->addWidget(editBtn);
            aLay->addWidget(delBtn);
        }
        view.table->setCellWidget(i, 8, actionWrap);
        view.table->setRowHeight(i, 44);
    }
}

void MainWindow::submitReportForm(const QString& type, ReportForm& form) {
    Item item;
    item.id = form.idEdit->text().trimmed().toStdString();
    item.name = form.nameEdit->text().trimmed().toStdString();
    item.category = form.categoryCombo->currentText().toStdString();
    item.location = form.locationEdit->text().trimmed().toStdString();
    item.reportDate = form.dateEdit->text().trimmed().toStdString();
    item.reporterName = form.reporterEdit->text().trimmed().toStdString();
    item.reporterContact = form.contactEdit->text().trimmed().toStdString();
    item.description = form.descEdit->toPlainText().trimmed().toStdString();
    item.type = type.toStdString();
    item.status = "Active";
    item.isSample = false;

    const bool atHead = form.insertHeadCheck->isChecked();
    auto res = service_->addItem(item, currentRole_.toStdString(), atHead);
    showToast(QString::fromStdString(res.message), !res.success);
    if (!res.success) {
        return;
    }

    auto matches = service_->findSmartMatches(item, 15);
    populateMatchTable(form.matchTable, matches);
    form.matchBanner->setText(
        QString("Report %1 saved! Rule-Based Smart Matching found %2 candidate match(es).")
            .arg(QString::fromStdString(item.id))
            .arg(matches.size()));

    form.idEdit->setText(QString::fromStdString(service_->generateNextItemId()));
    form.nameEdit->clear();
    form.locationEdit->clear();
    form.descEdit->clear();
    refreshAllViews();
}

void MainWindow::populateMatchTable(QTableWidget* table, const dsa::DynamicArray<MatchResult>& matches) {
    table->clearContents();
    table->setRowCount(0);
    table->verticalHeader()->setDefaultSectionSize(42);
    table->setRowCount(matches.size());
    for (int i = 0; i < matches.size(); ++i) {
        const MatchResult& m = matches[i];
        const QString candId = QString::fromStdString(m.candidateItem.id);

        auto* scoreItem = new QTableWidgetItem(QString("%1%").arg(m.score));
        scoreItem->setForeground(QColor(m.score >= 55 ? "#10B981" : (m.score >= 30 ? "#22D3EE" : "#F59E0B")));
        table->setItem(i, 0, scoreItem);
        table->setItem(i, 1, new QTableWidgetItem(candId));
        table->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(m.candidateItem.name)));
        table->setItem(i, 3, new QTableWidgetItem(QString::fromStdString(m.candidateItem.location)));

        QString reasons;
        for (int r = 0; r < m.reasons.size(); ++r) {
            if (r > 0) reasons += "; ";
            reasons += QString::fromStdString(m.reasons[r]);
        }
        table->setItem(i, 4, new QTableWidgetItem(reasons));

        auto* wrap = new QWidget();
        auto* wLay = new QHBoxLayout(wrap);
        wLay->setContentsMargins(6, 4, 6, 4);
        auto* btn = new QPushButton("View", wrap);
        btn->setProperty("variant", "primary");
        connect(btn, &QPushButton::clicked, this, [this, candId]() { openItemDetails(candId); });
        wLay->addWidget(btn);
        table->setCellWidget(i, 5, wrap);
        table->setRowHeight(i, 42);
    }
}

void MainWindow::openItemDetails(const QString& itemId) {
    selectedItemId_ = itemId;
    navigateTo(PageIndex::ItemDetails);
}

void MainWindow::refreshItemDetails() {
    if (selectedItemId_.isEmpty()) return;
    const Item* item = service_->findItemById(selectedItemId_.toStdString());
    if (!item) return;

    detailTitle_->setText(QString("%1 — %2").arg(
        QString::fromStdString(item->id), QString::fromStdString(item->name)));
    detailMeta_->setText(
        QString("Type: %1   |   Category: %2   |   Status: %3   |   Origin: %4\n"
                "Location: %5   |   Report Date: %6\n"
                "Reporter: %7 (%8)")
            .arg(QString::fromStdString(item->type),
                 QString::fromStdString(item->category),
                 QString::fromStdString(item->status),
                 item->isSample ? "Sample Demo Data" : "User-Entered Record",
                 QString::fromStdString(item->location),
                 QString::fromStdString(item->reportDate),
                 QString::fromStdString(item->reporterName),
                 QString::fromStdString(item->reporterContact)));
    detailDesc_->setPlainText(QString::fromStdString(item->description));

    const bool canClaim = (item->type == "Found" && item->status == "Active");
    detailClaimBtn_->setVisible(canClaim);
    const bool isAdmin = (currentRole_ == "Admin");
    detailEditBtn_->setVisible(isAdmin);
    detailDeleteBtn_->setVisible(isAdmin);

    auto matches = service_->findSmartMatches(*item, 10);
    populateMatchTable(detailMatchesTable_, matches);
}

void MainWindow::openEditItemDialog(const QString& itemId) {
    const Item* existing = service_->findItemById(itemId.toStdString());
    if (!existing) {
        showToast("Item no longer exists.", true);
        return;
    }
    ItemFormDialog dlg("Edit Campus Item", existing, itemId, this);
    if (dlg.exec() == QDialog::Accepted) {
        Item updated = dlg.buildItem();
        auto res = service_->updateItem(updated, currentRole_.toStdString());
        showToast(QString::fromStdString(res.message), !res.success);
        refreshAllViews();
    }
}

void MainWindow::confirmDeleteItem(const QString& itemId) {
    if (QMessageBox::question(this, "Confirm Delete",
                              QString("Delete item %1 from Linked List, BST, and AVL Tree? (Reversible via Undo Stack)")
                                  .arg(itemId)) != QMessageBox::Yes) {
        return;
    }
    auto res = service_->deleteItem(itemId.toStdString(), currentRole_.toStdString());
    showToast(QString::fromStdString(res.message), !res.success);
    if (stack_->currentIndex() == static_cast<int>(PageIndex::ItemDetails)) {
        navigateTo(previousPage_);
    } else {
        refreshAllViews();
    }
}

void MainWindow::startClaimForItem(const QString& itemId) {
    navigateTo(PageIndex::SubmitClaim);
    const int idx = claimItemCombo_->findData(itemId);
    if (idx >= 0) {
        claimItemCombo_->setCurrentIndex(idx);
    }
}

void MainWindow::refreshSearchMatchesPage() {
    if (!smItemSelector_) return;
    const QString prev = smItemSelector_->currentData().toString();
    smItemSelector_->blockSignals(true);
    smItemSelector_->clear();
    dsa::DynamicArray<Item> all = service_->getAllItems();
    for (int i = 0; i < all.size(); ++i) {
        const QString id = QString::fromStdString(all[i].id);
        const QString label = QString("[%1] %2 — %3 (%4)")
                                  .arg(QString::fromStdString(all[i].type),
                                       id,
                                       QString::fromStdString(all[i].name),
                                       QString::fromStdString(all[i].location));
        smItemSelector_->addItem(label, id);
    }
    const int idx = smItemSelector_->findData(prev);
    if (idx >= 0) smItemSelector_->setCurrentIndex(idx);
    smItemSelector_->blockSignals(false);

    if (smItemSelector_->count() > 0) {
        const Item* target = service_->findItemById(smItemSelector_->currentData().toString().toStdString());
        if (target) {
            populateMatchTable(smMatchTable_, service_->findSmartMatches(*target, 10));
        }
    }
}

void MainWindow::refreshSubmitClaimPage() {
    if (!claimItemCombo_) return;
    const QString prev = claimItemCombo_->currentData().toString();
    claimItemCombo_->clear();
    dsa::DynamicArray<Item> all = service_->getAllItems();
    for (int i = 0; i < all.size(); ++i) {
        if (all[i].type == "Found" && all[i].status == "Active") {
            const QString id = QString::fromStdString(all[i].id);
            claimItemCombo_->addItem(
                QString("%1 — %2 (%3)").arg(id, QString::fromStdString(all[i].name), QString::fromStdString(all[i].location)),
                id);
        }
    }
    const int idx = claimItemCombo_->findData(prev);
    if (idx >= 0) claimItemCombo_->setCurrentIndex(idx);
}

void MainWindow::refreshMyClaimsPage() {
    if (!myClaimsTable_) return;
    const QString q = myClaimsFilterEdit_->text().trimmed().toLower();
    dsa::DynamicArray<Claim> claims = service_->getAllClaims();

    dsa::DynamicArray<Claim> filtered;
    for (int i = 0; i < claims.size(); ++i) {
        const Claim& c = claims[i];
        const QString hay = QString("%1 %2 %3 %4 %5")
                                .arg(QString::fromStdString(c.claimId),
                                     QString::fromStdString(c.itemId),
                                     QString::fromStdString(c.claimantName),
                                     QString::fromStdString(c.claimantId),
                                     QString::fromStdString(c.status))
                                .toLower();
        if (q.isEmpty() || hay.contains(q)) {
            filtered.pushBack(c);
        }
    }

    myClaimsTable_->setRowCount(filtered.size());
    for (int i = 0; i < filtered.size(); ++i) {
        const Claim& c = filtered[i];
        myClaimsTable_->setItem(i, 0, new QTableWidgetItem(QString::fromStdString(c.claimId)));
        myClaimsTable_->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(c.itemId)));
        myClaimsTable_->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(c.claimantName)));
        myClaimsTable_->setItem(i, 3, new QTableWidgetItem(QString::fromStdString(c.claimantId)));
        myClaimsTable_->setItem(i, 4, new QTableWidgetItem(QString::fromStdString(c.submitDate)));
        myClaimsTable_->setItem(i, 5, makeStatusCell(c.status));

        const int pos = service_->getClaimQueuePosition(c.claimId);
        myClaimsTable_->setItem(i, 6, new QTableWidgetItem(pos > 0 ? QString("Queue #%1").arg(pos) : "Processed"));
        myClaimsTable_->setItem(i, 7, new QTableWidgetItem(QString::fromStdString(c.adminNote)));
    }
}

void MainWindow::refreshAdminClaimsPage() {
    if (!adminPendingTable_) return;

    Claim front;
    const bool hasPending = service_->peekNextPendingClaim(front);
    adminApproveBtn_->setEnabled(hasPending);
    adminRejectBtn_->setEnabled(hasPending);
    if (hasPending) {
        adminQueueFrontLabel_->setText(
            QString("Claim ID: %1   |   Target Item: %2   |   Claimant: %3 (%4)\n"
                    "Submitted: %5   |   Contact: %6\n"
                    "Proof of Ownership: %7")
                .arg(QString::fromStdString(front.claimId),
                     QString::fromStdString(front.itemId),
                     QString::fromStdString(front.claimantName),
                     QString::fromStdString(front.claimantId),
                     QString::fromStdString(front.submitDate),
                     QString::fromStdString(front.contact),
                     QString::fromStdString(front.proofDescription)));
    } else {
        adminQueueFrontLabel_->setText("FIFO Queue is empty. No pending claims awaiting review.");
    }

    dsa::DynamicArray<Claim> pending = service_->getPendingClaims();
    adminPendingTable_->setRowCount(pending.size());
    for (int i = 0; i < pending.size(); ++i) {
        adminPendingTable_->setItem(i, 0, new QTableWidgetItem(i == 0 ? "#1 (NEXT)" : QString("#%1").arg(i + 1)));
        adminPendingTable_->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(pending[i].claimId)));
        adminPendingTable_->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(pending[i].itemId)));
        adminPendingTable_->setItem(i, 3, new QTableWidgetItem(QString::fromStdString(pending[i].claimantName)));
        adminPendingTable_->setItem(i, 4, new QTableWidgetItem(QString::fromStdString(pending[i].submitDate)));
        adminPendingTable_->setItem(i, 5, new QTableWidgetItem(QString::fromStdString(pending[i].proofDescription)));
    }

    dsa::DynamicArray<Claim> all = service_->getAllClaims();
    adminHistoryTable_->clearContents();
    adminHistoryTable_->setRowCount(0);
    adminHistoryTable_->verticalHeader()->setDefaultSectionSize(42);
    adminHistoryTable_->setRowCount(all.size());
    for (int i = 0; i < all.size(); ++i) {
        const Claim& c = all[i];
        const QString cId = QString::fromStdString(c.claimId);
        adminHistoryTable_->setItem(i, 0, new QTableWidgetItem(cId));
        adminHistoryTable_->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(c.itemId)));
        adminHistoryTable_->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(c.claimantName)));
        adminHistoryTable_->setItem(i, 3, new QTableWidgetItem(QString::fromStdString(c.submitDate)));
        adminHistoryTable_->setItem(i, 4, makeStatusCell(c.status));
        adminHistoryTable_->setItem(i, 5, new QTableWidgetItem(QString::fromStdString(c.adminNote)));

        if (c.status == "Approved") {
            auto* wrap = new QWidget();
            auto* wLay = new QHBoxLayout(wrap);
            wLay->setContentsMargins(6, 4, 6, 4);
            auto* retBtn = new QPushButton("Mark Returned", wrap);
            retBtn->setProperty("variant", "success");
            connect(retBtn, &QPushButton::clicked, this, [this, cId]() {
                auto res = service_->markClaimItemReturned(cId.toStdString(), currentRole_.toStdString());
                showToast(QString::fromStdString(res.message), !res.success);
                refreshAllViews();
            });
            wLay->addWidget(retBtn);
            adminHistoryTable_->setCellWidget(i, 6, wrap);
        } else {
            adminHistoryTable_->setItem(i, 6, new QTableWidgetItem("—"));
        }
        adminHistoryTable_->setRowHeight(i, 42);
    }
}

void MainWindow::refreshActivityPage() {
    if (!activityTable_) return;
    ActionRecord top;
    if (service_->peekTopActivity(top)) {
        undoTopLabel_->setText(
            QString("Stack Top: %1  (%2) — %3")
                .arg(QString::fromStdString(top.description),
                     QString::fromStdString(top.timestamp),
                     top.undoable ? "Supported for Undo" : "Audit Record (Non-Undoable)"));
        undoBtn_->setEnabled(true);
    } else {
        undoTopLabel_->setText("Activity Stack is empty.");
        undoBtn_->setEnabled(false);
    }

    dsa::DynamicArray<ActionRecord> hist = service_->getActivityHistory();
    activityTable_->setRowCount(hist.size());
    for (int i = 0; i < hist.size(); ++i) {
        const ActionRecord& r = hist[i];
        activityTable_->setItem(i, 0, new QTableWidgetItem(i == 0 ? "TOP (0)" : QString::number(i)));
        activityTable_->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(actionTypeToString(r.actionType))));
        activityTable_->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(r.actor)));
        activityTable_->setItem(i, 3, new QTableWidgetItem(QString::fromStdString(r.timestamp)));
        auto* uCell = new QTableWidgetItem(r.undoable ? "Undoable" : "Audit Only");
        uCell->setForeground(QColor(r.undoable ? "#10B981" : "#94A3B8"));
        activityTable_->setItem(i, 4, uCell);
        activityTable_->setItem(i, 5, new QTableWidgetItem(QString::fromStdString(r.description)));
    }
}

void MainWindow::refreshStatsPage() {
    if (!statsOverviewLabel_) return;
    const services::DashboardStats s = service_->getDashboardStats();
    statsOverviewLabel_->setText(
        QString("Total Items in Singly Linked List: %1   (Lost: %2 [Active: %3]  |  Found: %4 [Active: %5])\n"
                "Claimed Items: %6   |   Returned Items: %7   |   Sample Records: %8   |   User-Entered Records: %9\n"
                "Claims Summary: Total %10  (Pending FIFO: %11  |  Approved: %12  |  Rejected: %13)\n"
                "Synchronized Tree Indexes: BST Nodes = %14 (Height: %15)  |  AVL Nodes = %16 (Height: %17)")
            .arg(s.totalItems).arg(s.totalLost).arg(s.activeLost).arg(s.totalFound).arg(s.activeFound)
            .arg(s.claimedItems).arg(s.returnedItems).arg(s.sampleItems).arg(s.userItems)
            .arg(s.totalClaims).arg(s.pendingClaims).arg(s.approvedClaims).arg(s.rejectedClaims)
            .arg(service_->bstIndex().size()).arg(service_->bstIndex().height())
            .arg(service_->avlIndex().size()).arg(service_->avlIndex().height()));

    dsa::DynamicArray<std::string> cats = services::CampusService::categories();
    dsa::DynamicArray<Item> all = service_->getAllItems();
    statsCategoryTable_->setRowCount(cats.size());
    for (int c = 0; c < cats.size(); ++c) {
        int lost = 0, found = 0;
        for (int i = 0; i < all.size(); ++i) {
            if (all[i].category == cats[c]) {
                if (all[i].type == "Lost") ++lost;
                else ++found;
            }
        }
        statsCategoryTable_->setItem(c, 0, new QTableWidgetItem(QString::fromStdString(cats[c])));
        statsCategoryTable_->setItem(c, 1, new QTableWidgetItem(QString::number(lost)));
        statsCategoryTable_->setItem(c, 2, new QTableWidgetItem(QString::number(found)));
        statsCategoryTable_->setItem(c, 3, new QTableWidgetItem(QString::number(lost + found)));
    }
}

} // namespace campus::ui
