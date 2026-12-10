#pragma once

#include "../models/Item.h"
#include <QComboBox>
#include <QDialog>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QString>

namespace campus::ui {

/**
 * @brief Modal dialog for adding or editing a Lost/Found item record.
 */
class ItemFormDialog : public QDialog {
    Q_OBJECT

public:
    explicit ItemFormDialog(const QString& title,
                            const Item* existingItem,
                            const QString& suggestedId,
                            QWidget* parent = nullptr);

    Item buildItem() const;

private slots:
    void onAcceptClicked();

private:
    bool isEditMode_ = false;
    bool existingIsSample_ = false;

    QLineEdit* idEdit_ = nullptr;
    QLineEdit* nameEdit_ = nullptr;
    QComboBox* categoryCombo_ = nullptr;
    QComboBox* typeCombo_ = nullptr;
    QComboBox* statusCombo_ = nullptr;
    QLineEdit* locationEdit_ = nullptr;
    QLineEdit* dateEdit_ = nullptr;
    QLineEdit* reporterNameEdit_ = nullptr;
    QLineEdit* reporterContactEdit_ = nullptr;
    QPlainTextEdit* descriptionEdit_ = nullptr;
};

/**
 * @brief Modal dialog for entering an administrator review note on Approve/Reject.
 */
class ClaimDecisionDialog : public QDialog {
    Q_OBJECT

public:
    explicit ClaimDecisionDialog(bool approving,
                                 const QString& claimId,
                                 const QString& itemId,
                                 QWidget* parent = nullptr);

    QString adminNote() const;

private:
    QPlainTextEdit* noteEdit_ = nullptr;
};

} // namespace campus::ui
