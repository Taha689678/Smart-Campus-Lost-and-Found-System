#pragma once

#include "../services/CampusService.h"
#include "DsaLabWidget.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTimer>

namespace campus::ui {

enum class PageIndex {
    Login = 0,
    Dashboard,
    LostItems,
    FoundItems,
    ReportLost,
    ReportFound,
    ItemDetails,
    SearchMatches,
    SubmitClaim,
    MyClaims,
    AdminClaims,
    AdminItems,
    ActivityUndo,
    DsaLab,
    StatsAbout
};

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(services::CampusService* service, QWidget* parent = nullptr);

    // Exposed for automated UI verification / testing
    void loginAs(const QString& role, const QString& username);
    void navigateTo(PageIndex page);
    int pageCount() const { return stack_ ? stack_->count() : 0; }
    DsaLabWidget* dsaLab() const { return dsaLab_; }

private slots:
    void showToast(const QString& message, bool isError = false, bool isInfo = false);

private:
    services::CampusService* service_ = nullptr;
    QString currentRole_;
    QString currentUser_;
    QString selectedItemId_;
    PageIndex previousPage_ = PageIndex::Dashboard;

    // Shell widgets
    QWidget* rootContainer_ = nullptr;
    QFrame* sidebar_ = nullptr;
    QFrame* topBar_ = nullptr;
    QLabel* pageTitleLabel_ = nullptr;
    QLabel* pageSubtitleLabel_ = nullptr;
    QLabel* roleBadgeLabel_ = nullptr;
    QPushButton* switchRoleBtn_ = nullptr;
    QFrame* toastBanner_ = nullptr;
    QLabel* toastLabel_ = nullptr;
    QTimer* toastTimer_ = nullptr;
    QStackedWidget* stack_ = nullptr;

    // Sidebar navigation buttons
    QPushButton* navDashboard_ = nullptr;
    QPushButton* navLost_ = nullptr;
    QPushButton* navFound_ = nullptr;
    QPushButton* navReportLost_ = nullptr;
    QPushButton* navReportFound_ = nullptr;
    QPushButton* navSearchMatch_ = nullptr;
    QPushButton* navSubmitClaim_ = nullptr;
    QPushButton* navMyClaims_ = nullptr;
    QPushButton* navAdminClaims_ = nullptr;
    QPushButton* navAdminItems_ = nullptr;
    QPushButton* navActivity_ = nullptr;
    QPushButton* navDsaLab_ = nullptr;
    QPushButton* navStats_ = nullptr;
    QLabel* adminSectionLabel_ = nullptr;

    // 1. Login Page
    QLineEdit* loginUserEdit_ = nullptr;
    QLineEdit* loginPassEdit_ = nullptr;
    QComboBox* loginRoleCombo_ = nullptr;

    // 2. Dashboard Page
    QLabel* dashLostVal_ = nullptr;
    QLabel* dashFoundVal_ = nullptr;
    QLabel* dashPendingVal_ = nullptr;
    QLabel* dashReturnedVal_ = nullptr;
    QTableWidget* dashActivityTable_ = nullptr;
    QLabel* dashQueueSummary_ = nullptr;

    // 3 & 4. Lost / Found Items Pages
    struct ItemTableView {
        QLineEdit* searchEdit = nullptr;
        QComboBox* categoryCombo = nullptr;
        QComboBox* statusCombo = nullptr;
        QComboBox* originCombo = nullptr;
        QComboBox* sortAlgoCombo = nullptr;
        QComboBox* sortFieldCombo = nullptr;
        QComboBox* sortOrderCombo = nullptr;
        QLabel* metricsLabel = nullptr;
        QTableWidget* table = nullptr;
    };
    ItemTableView lostView_;
    ItemTableView foundView_;
    ItemTableView adminItemsView_;

    // 5 & 6. Report Lost / Report Found Pages
    struct ReportForm {
        QLineEdit* idEdit = nullptr;
        QLineEdit* nameEdit = nullptr;
        QComboBox* categoryCombo = nullptr;
        QLineEdit* locationEdit = nullptr;
        QLineEdit* dateEdit = nullptr;
        QLineEdit* reporterEdit = nullptr;
        QLineEdit* contactEdit = nullptr;
        QPlainTextEdit* descEdit = nullptr;
        QCheckBox* insertHeadCheck = nullptr;
        QTableWidget* matchTable = nullptr;
        QLabel* matchBanner = nullptr;
    };
    ReportForm reportLostForm_;
    ReportForm reportFoundForm_;

    // 7. Item Details Page
    QLabel* detailTitle_ = nullptr;
    QLabel* detailMeta_ = nullptr;
    QPlainTextEdit* detailDesc_ = nullptr;
    QTableWidget* detailMatchesTable_ = nullptr;
    QPushButton* detailClaimBtn_ = nullptr;
    QPushButton* detailEditBtn_ = nullptr;
    QPushButton* detailDeleteBtn_ = nullptr;

    // 8. Search & Smart Matches Page
    QLineEdit* smIdSearchEdit_ = nullptr;
    QLabel* smIdResultLabel_ = nullptr;
    QComboBox* smItemSelector_ = nullptr;
    QTableWidget* smMatchTable_ = nullptr;

    // 9. Submit Claim Page
    QComboBox* claimItemCombo_ = nullptr;
    QLineEdit* claimIdEdit_ = nullptr;
    QLineEdit* claimNameEdit_ = nullptr;
    QLineEdit* claimStudentIdEdit_ = nullptr;
    QLineEdit* claimContactEdit_ = nullptr;
    QLineEdit* claimDateEdit_ = nullptr;
    QPlainTextEdit* claimProofEdit_ = nullptr;

    // 10. My Claims Page
    QLineEdit* myClaimsFilterEdit_ = nullptr;
    QTableWidget* myClaimsTable_ = nullptr;

    // 11. Admin Claims Page
    QLabel* adminQueueFrontLabel_ = nullptr;
    QLineEdit* adminNoteEdit_ = nullptr;
    QPushButton* adminApproveBtn_ = nullptr;
    QPushButton* adminRejectBtn_ = nullptr;
    QTableWidget* adminPendingTable_ = nullptr;
    QTableWidget* adminHistoryTable_ = nullptr;

    // 13. Activity / Undo Page
    QLabel* undoTopLabel_ = nullptr;
    QPushButton* undoBtn_ = nullptr;
    QTableWidget* activityTable_ = nullptr;

    // 14. DSA Lab
    DsaLabWidget* dsaLab_ = nullptr;

    // 15. Statistics & About Page
    QLabel* statsOverviewLabel_ = nullptr;
    QTableWidget* statsCategoryTable_ = nullptr;

    // Builders
    void setupShell();
    QWidget* buildLoginPage();
    QWidget* buildDashboardPage();
    QWidget* buildItemBrowsePage(const QString& typeFilter, ItemTableView& view, bool adminMode);
    QWidget* buildReportItemPage(const QString& type, ReportForm& form);
    QWidget* buildItemDetailsPage();
    QWidget* buildSearchMatchesPage();
    QWidget* buildSubmitClaimPage();
    QWidget* buildMyClaimsPage();
    QWidget* buildAdminClaimsPage();
    QWidget* buildActivityUndoPage();
    QWidget* buildStatsAboutPage();

    // Refreshers
    void refreshAllViews();
    void refreshDashboard();
    void refreshItemTable(const QString& typeFilter, ItemTableView& view, bool adminMode);
    void refreshItemDetails();
    void refreshSearchMatchesPage();
    void refreshSubmitClaimPage();
    void refreshMyClaimsPage();
    void refreshAdminClaimsPage();
    void refreshActivityPage();
    void refreshStatsPage();

    // Actions
    void openItemDetails(const QString& itemId);
    void openEditItemDialog(const QString& itemId);
    void confirmDeleteItem(const QString& itemId);
    void startClaimForItem(const QString& itemId);
    void submitReportForm(const QString& type, ReportForm& form);
    void populateMatchTable(QTableWidget* table, const dsa::DynamicArray<MatchResult>& matches);
    void updateActiveNav(PageIndex page);
};

} // namespace campus::ui
