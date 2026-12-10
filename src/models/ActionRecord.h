#pragma once

#include "Item.h"
#include <string>

namespace campus {

/**
 * @brief Types of user/admin actions recorded on the custom LIFO Stack.
 *
 * AddItem, UpdateItem, and DeleteItem carry complete before/after Item
 * snapshots so they can be accurately reversed via Undo. Claim operations
 * are recorded for audit visibility and clearly marked non-undoable.
 */
enum class ActionType {
    AddItem,
    UpdateItem,
    DeleteItem,
    SubmitClaim,
    ApproveClaim,
    RejectClaim,
    MarkReturned
};

inline std::string actionTypeToString(ActionType type) {
    switch (type) {
        case ActionType::AddItem:      return "AddItem";
        case ActionType::UpdateItem:   return "UpdateItem";
        case ActionType::DeleteItem:   return "DeleteItem";
        case ActionType::SubmitClaim:  return "SubmitClaim";
        case ActionType::ApproveClaim: return "ApproveClaim";
        case ActionType::RejectClaim:  return "RejectClaim";
        case ActionType::MarkReturned: return "MarkReturned";
    }
    return "Unknown";
}

inline ActionType stringToActionType(const std::string& str) {
    if (str == "AddItem")      return ActionType::AddItem;
    if (str == "UpdateItem")   return ActionType::UpdateItem;
    if (str == "DeleteItem")   return ActionType::DeleteItem;
    if (str == "SubmitClaim")  return ActionType::SubmitClaim;
    if (str == "ApproveClaim") return ActionType::ApproveClaim;
    if (str == "RejectClaim")  return ActionType::RejectClaim;
    if (str == "MarkReturned") return ActionType::MarkReturned;
    return ActionType::SubmitClaim;
}

/**
 * @brief A single entry stored on the custom LIFO Activity & Undo Stack.
 */
struct ActionRecord {
    ActionType actionType = ActionType::AddItem;
    std::string description;   // Human-readable summary of what occurred
    std::string timestamp;     // Date/time string, e.g., "2026-12-10 14:30"
    std::string actor;         // "Student" or "Admin"
    bool undoable = false;     // True only when full reversal state is stored
    bool hasBeforeItem = false;
    Item beforeItem;           // Item state prior to UpdateItem or DeleteItem
    bool hasAfterItem = false;
    Item afterItem;            // Item state created by AddItem or UpdateItem
    bool isSample = false;
};

} // namespace campus
