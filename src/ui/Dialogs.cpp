#include "Dialogs.h"
#include "../services/CampusService.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

namespace campus::ui {

ItemFormDialog::ItemFormDialog(const QString& title,
                               const Item* existingItem,
                               const QString& suggestedId,
                               QWidget* parent)
    : QDialog(parent) {
    setWindowTitle(title);
    setMinimumWidth(520);

    isEditMode_ = (existingItem != nullptr);
    if (existingItem != nullptr) {
        existingIsSample_ = existingItem->isSample;
    }

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(14);
    mainLayout->setContentsMargins(20, 20, 20, 20);

    auto* header = new QLabel(title, this);
    header->setObjectName("CardTitle");
    mainLayout->addWidget(header);

    auto* form = new QFormLayout();
    form->setSpacing(10);

    idEdit_ = new QLineEdit(this);
    idEdit_->setPlaceholderText("e.g., ITM-1009");
    idEdit_->setText(existingItem ? QString::fromStdString(existingItem->id) : suggestedId);
    if (isEditMode_) {
        idEdit_->setReadOnly(true);
    }

    nameEdit_ = new QLineEdit(this);
    nameEdit_->setPlaceholderText("e.g., Silver MacBook Air");
    if (existingItem) nameEdit_->setText(QString::fromStdString(existingItem->name));

    categoryCombo_ = new QComboBox(this);
    dsa::DynamicArray<std::string> cats = services::CampusService::categories();
    for (int i = 0; i < cats.size(); ++i) {
        categoryCombo_->addItem(QString::fromStdString(cats[i]));
    }
    if (existingItem) {
        categoryCombo_->setCurrentText(QString::fromStdString(existingItem->category));
    }

    typeCombo_ = new QComboBox(this);
    typeCombo_->addItems({"Lost", "Found"});
    if (existingItem) {
        typeCombo_->setCurrentText(QString::fromStdString(existingItem->type));
    }

    statusCombo_ = new QComboBox(this);
    statusCombo_->addItems({"Active", "Claimed", "Returned"});
    if (existingItem) {
        statusCombo_->setCurrentText(QString::fromStdString(existingItem->status));
    }

    locationEdit_ = new QLineEdit(this);
    locationEdit_->setPlaceholderText("e.g., Central Library 2nd Floor");
    if (existingItem) locationEdit_->setText(QString::fromStdString(existingItem->location));

    dateEdit_ = new QLineEdit(this);
    dateEdit_->setPlaceholderText("YYYY-MM-DD");
    dateEdit_->setText(existingItem ? QString::fromStdString(existingItem->reportDate)
                                    : QString::fromStdString(services::CampusService::currentDateStr()));

    reporterNameEdit_ = new QLineEdit(this);
    reporterNameEdit_->setPlaceholderText("Reporter full name");
    if (existingItem) reporterNameEdit_->setText(QString::fromStdString(existingItem->reporterName));

    reporterContactEdit_ = new QLineEdit(this);
    reporterContactEdit_->setPlaceholderText("Email or phone");
    if (existingItem) reporterContactEdit_->setText(QString::fromStdString(existingItem->reporterContact));

    descriptionEdit_ = new QPlainTextEdit(this);
    descriptionEdit_->setPlaceholderText("Color, brand, stickers, unique identifiers...");
    descriptionEdit_->setMinimumHeight(85);
    if (existingItem) descriptionEdit_->setPlainText(QString::fromStdString(existingItem->description));

    form->addRow("Item ID *:", idEdit_);
    form->addRow("Item Name *:", nameEdit_);
    form->addRow("Category *:", categoryCombo_);
    form->addRow("Type *:", typeCombo_);
    form->addRow("Status *:", statusCombo_);
    form->addRow("Location *:", locationEdit_);
    form->addRow("Report Date *:", dateEdit_);
    form->addRow("Reporter Name *:", reporterNameEdit_);
    form->addRow("Reporter Contact *:", reporterContactEdit_);
    form->addRow("Description:", descriptionEdit_);

    mainLayout->addLayout(form);

    auto* btnRow = new QHBoxLayout();
    btnRow->addStretch();
    auto* cancelBtn = new QPushButton("Cancel", this);
    auto* saveBtn = new QPushButton(isEditMode_ ? "Save Changes" : "Add Item", this);
    saveBtn->setProperty("variant", "primary");

    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    connect(saveBtn, &QPushButton::clicked, this, &ItemFormDialog::onAcceptClicked);

    btnRow->addWidget(cancelBtn);
    btnRow->addWidget(saveBtn);
    mainLayout->addLayout(btnRow);
}

void ItemFormDialog::onAcceptClicked() {
    Item candidate = buildItem();
    if (!services::CampusService::isValidIdToken(candidate.id)) {
        QMessageBox::warning(this, "Validation Error", "Item ID must be 1-24 alphanumeric characters, '-' or '_'.");
        return;
    }
    if (candidate.name.empty() || candidate.location.empty() ||
        candidate.reporterName.empty() || candidate.reporterContact.empty()) {
        QMessageBox::warning(this, "Validation Error", "Please complete all required (*) fields.");
        return;
    }
    if (!services::CampusService::isValidDate(candidate.reportDate)) {
        QMessageBox::warning(this, "Validation Error", "Report Date must follow YYYY-MM-DD format.");
        return;
    }
    accept();
}

Item ItemFormDialog::buildItem() const {
    Item item;
    item.id = idEdit_->text().trimmed().toStdString();
    item.name = nameEdit_->text().trimmed().toStdString();
    item.category = categoryCombo_->currentText().trimmed().toStdString();
    item.type = typeCombo_->currentText().trimmed().toStdString();
    item.status = statusCombo_->currentText().trimmed().toStdString();
    item.location = locationEdit_->text().trimmed().toStdString();
    item.reportDate = dateEdit_->text().trimmed().toStdString();
    item.reporterName = reporterNameEdit_->text().trimmed().toStdString();
    item.reporterContact = reporterContactEdit_->text().trimmed().toStdString();
    item.description = descriptionEdit_->toPlainText().trimmed().toStdString();
    item.isSample = existingIsSample_;
    return item;
}

ClaimDecisionDialog::ClaimDecisionDialog(bool approving,
                                         const QString& claimId,
                                         const QString& itemId,
                                         QWidget* parent)
    : QDialog(parent) {
    setWindowTitle(approving ? "Approve Claim (FIFO)" : "Reject Claim (FIFO)");
    setMinimumWidth(440);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(12);

    auto* title = new QLabel(
        QString("%1 Claim %2 for Item %3")
            .arg(approving ? "Approve" : "Reject", claimId, itemId),
        this);
    title->setObjectName("CardTitle");
    layout->addWidget(title);

    auto* hint = new QLabel(
        approving
            ? "Add verification notes (e.g., student ID & serial number verified)."
            : "Explain why the ownership proof could not be verified.",
        this);
    hint->setObjectName("CardMuted");
    hint->setWordWrap(true);
    layout->addWidget(hint);

    noteEdit_ = new QPlainTextEdit(this);
    noteEdit_->setMinimumHeight(80);
    noteEdit_->setPlainText(approving ? "Ownership proof verified at Lost & Found desk."
                                      : "Proof description did not match item details.");
    layout->addWidget(noteEdit_);

    auto* btnRow = new QHBoxLayout();
    btnRow->addStretch();
    auto* cancelBtn = new QPushButton("Cancel", this);
    auto* confirmBtn = new QPushButton(approving ? "Confirm Approval" : "Confirm Rejection", this);
    confirmBtn->setProperty("variant", approving ? "success" : "danger");

    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    connect(confirmBtn, &QPushButton::clicked, this, &QDialog::accept);

    btnRow->addWidget(cancelBtn);
    btnRow->addWidget(confirmBtn);
    layout->addLayout(btnRow);
}

QString ClaimDecisionDialog::adminNote() const {
    return noteEdit_->toPlainText().trimmed();
}

} // namespace campus::ui
