#include "CampusService.h"
#include "SmartMatcher.h"

#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <ctime>

namespace campus::services {

CampusService::CampusService(const std::string& dataDir) : storage_(dataDir) {}

dsa::DynamicArray<std::string> CampusService::categories() {
    dsa::DynamicArray<std::string> list(8);
    list.pushBack("Electronics");
    list.pushBack("ID Cards & Wallets");
    list.pushBack("Books & Stationery");
    list.pushBack("Keys & Access");
    list.pushBack("Bags & Accessories");
    list.pushBack("Clothing");
    list.pushBack("Other");
    return list;
}

bool CampusService::isValidIdToken(const std::string& id) {
    if (id.empty() || id.size() > 24) {
        return false;
    }
    for (char ch : id) {
        if (!std::isalnum(static_cast<unsigned char>(ch)) && ch != '-' && ch != '_') {
            return false;
        }
    }
    return true;
}

bool CampusService::isValidDate(const std::string& dateStr) {
    if (dateStr.size() != 10 || dateStr[4] != '-' || dateStr[7] != '-') {
        return false;
    }
    for (size_t i = 0; i < dateStr.size(); ++i) {
        if (i == 4 || i == 7) continue;
        if (!std::isdigit(static_cast<unsigned char>(dateStr[i]))) {
            return false;
        }
    }
    const int year = std::atoi(dateStr.substr(0, 4).c_str());
    const int month = std::atoi(dateStr.substr(5, 2).c_str());
    const int day = std::atoi(dateStr.substr(8, 2).c_str());
    if (year < 2000 || year > 2100 || month < 1 || month > 12 || day < 1 || day > 31) {
        return false;
    }
    return true;
}

std::string CampusService::currentDateStr() {
    const std::time_t now = std::time(nullptr);
    std::tm tmBuf{};
#ifdef _WIN32
    localtime_s(&tmBuf, &now);
#else
    localtime_r(&now, &tmBuf);
#endif
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d",
                  tmBuf.tm_year + 1900, tmBuf.tm_mon + 1, tmBuf.tm_mday);
    return std::string(buffer);
}

std::string CampusService::currentTimestampStr() {
    const std::time_t now = std::time(nullptr);
    std::tm tmBuf{};
#ifdef _WIN32
    localtime_s(&tmBuf, &now);
#else
    localtime_r(&now, &tmBuf);
#endif
    char buffer[24];
    std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d %02d:%02d",
                  tmBuf.tm_year + 1900, tmBuf.tm_mon + 1, tmBuf.tm_mday,
                  tmBuf.tm_hour, tmBuf.tm_min);
    return std::string(buffer);
}

void CampusService::rebuildTreeIndexes() {
    bstIndex_.clear();
    avlIndex_.clear();
    dsa::DynamicArray<Item> all = items_.toArray();
    for (int i = 0; i < all.size(); ++i) {
        bstIndex_.insert(all[i].id, all[i].name);
        avlIndex_.insert(all[i].id, all[i].name);
    }
}

OperationResult CampusService::initialize(bool seedIfMissing) {
    storage::LoadResult itemLoad = storage_.loadItems(items_);
    storage::LoadResult claimLoad = storage_.loadClaims(allClaims_, pendingClaimsQueue_);
    storage::LoadResult actLoad = storage_.loadActivities(activityStack_);

    if (!itemLoad.success || !claimLoad.success || !actLoad.success) {
        return {false, itemLoad.message + " " + claimLoad.message + " " + actLoad.message};
    }

    if (seedIfMissing && itemLoad.fileMissing && claimLoad.fileMissing && items_.isEmpty()) {
        seedSampleData();
        OperationResult saveRes = saveAll();
        if (!saveRes.success) {
            return saveRes;
        }
        return {true, "Initialized with realistic campus sample records."};
    }

    rebuildTreeIndexes();
    std::string msg = "Loaded " + std::to_string(items_.count()) + " items, " +
                      std::to_string(allClaims_.size()) + " claims (" +
                      std::to_string(pendingClaimsQueue_.size()) + " pending).";
    const int skipped = itemLoad.skippedMalformed + claimLoad.skippedMalformed + actLoad.skippedMalformed;
    if (skipped > 0) {
        msg += " Skipped " + std::to_string(skipped) + " malformed CSV row(s).";
    }
    return {true, msg};
}

OperationResult CampusService::saveAll() {
    std::string err;
    if (!storage_.saveItems(items_, err)) {
        return {false, err};
    }
    if (!storage_.saveClaims(allClaims_, err)) {
        return {false, err};
    }
    if (!storage_.saveActivities(activityStack_, err)) {
        return {false, err};
    }
    return {true, "All records saved to CSV storage."};
}

OperationResult CampusService::resetToSampleData() {
    items_.clear();
    allClaims_.clear();
    pendingClaimsQueue_.clear();
    activityStack_.clear();
    seedSampleData();
    return saveAll();
}

void CampusService::seedSampleData() {
    const Item samples[] = {
        {"ITM-1004", "Dell XPS 13 Laptop", "Electronics",
         "Silver aluminum body with university robotics club sticker on lid and USB-C charger.",
         "Engineering Block Lab 204", "2026-12-06", "Lost", "Active",
         "Ayesha Khan", "ayesha.k@campus.edu", true},
        {"ITM-1002", "University Student ID Card", "ID Cards & Wallets",
         "Blue lanyard with smart campus card belonging to CS Department.",
         "Central Library 2nd Floor", "2026-12-07", "Found", "Active",
         "Library Helpdesk", "library@campus.edu", true},
        {"ITM-1007", "Silver Laptop in Grey Sleeve", "Electronics",
         "13-inch silver ultrabook with robotics decal found inside grey padded sleeve.",
         "Engineering Block Corridor", "2026-12-07", "Found", "Active",
         "Bilal Ahmed", "bilal.a@campus.edu", true},
        {"ITM-1001", "Casio fx-991EX Scientific Calculator", "Books & Stationery",
         "Black scientific calculator with initials H.R. written on back cover.",
         "Main Auditorium Hall A", "2026-12-05", "Found", "Claimed",
         "Security Desk", "security@campus.edu", true},
        {"ITM-1006", "Black Leather Wallet", "ID Cards & Wallets",
         "Bifold wallet containing metro card and cafeteria voucher, no cash.",
         "Student Cafeteria", "2026-12-08", "Lost", "Active",
         "Zainab Tariq", "zainab.t@campus.edu", true},
        {"ITM-1003", "Hostel Room Keychain (Room 312)", "Keys & Access",
         "Two brass keys on a green rubber fob marked North Hostel.",
         "Sports Complex Gate", "2026-12-04", "Found", "Returned",
         "Campus Guard", "guard@campus.edu", true},
        {"ITM-1005", "Data Structures & Algorithms Textbook", "Books & Stationery",
         "Hardcover Cormen textbook with yellow sticky tabs on Chapters 10-12.",
         "CS Department Seminar Room", "2026-12-09", "Lost", "Active",
         "Hamza Raza", "hamza.r@campus.edu", true},
        {"ITM-1008", "Navy Blue Backpack", "Bags & Accessories",
         "Water-resistant backpack with steel water bottle in side pocket.",
         "Central Library Reading Room", "2026-12-09", "Found", "Active",
         "Sana Malik", "sana.m@campus.edu", true}
    };

    for (const Item& item : samples) {
        items_.insertAtEnd(item);
    }
    rebuildTreeIndexes();

    Claim c1{"CLM-2001", "ITM-1001", "Hassan Raza", "CS-2023-045", "hassan.r@campus.edu",
             "Initials H.R. scratched lightly inside the battery cover.", "2026-12-06",
             "Approved", "Verified initials on calculator back.", true};
    Claim c2{"CLM-2002", "ITM-1003", "Usman Ali", "EE-2022-112", "usman.a@campus.edu",
             "North Hostel Room 312 resident; key tag matches hostel register.", "2026-12-05",
             "Returned", "Returned to student after ID verification.", true};
    Claim c3{"CLM-2003", "ITM-1002", "Fatima Noor", "CS-2024-019", "fatima.n@campus.edu",
             "Blue CS department lanyard with card number ending in 019.", "2026-12-08",
             "Pending", "", true};
    Claim c4{"CLM-2004", "ITM-1008", "Omar Farooq", "BBA-2023-088", "omar.f@campus.edu",
             "Steel bottle has a green mountain sticker and small dent at base.", "2026-12-10",
             "Pending", "", true};

    allClaims_.pushBack(c1);
    allClaims_.pushBack(c2);
    allClaims_.pushBack(c3);
    allClaims_.pushBack(c4);
    pendingClaimsQueue_.enqueue(c3);
    pendingClaimsQueue_.enqueue(c4);

    ActionRecord a1;
    a1.actionType = ActionType::AddItem;
    a1.description = "[Sample] Added Lost item ITM-1004 (Dell XPS 13 Laptop)";
    a1.timestamp = "2026-12-06 10:15";
    a1.actor = "Student";
    a1.undoable = false; // Sample baseline entries kept non-undoable by default
    a1.isSample = true;

    ActionRecord a2;
    a2.actionType = ActionType::SubmitClaim;
    a2.description = "[Sample] Submitted claim CLM-2003 for ITM-1002";
    a2.timestamp = "2026-12-08 13:40";
    a2.actor = "Student";
    a2.undoable = false;
    a2.isSample = true;

    ActionRecord a3;
    a3.actionType = ActionType::MarkReturned;
    a3.description = "[Sample] Marked ITM-1003 (Hostel Room Keychain) as Returned";
    a3.timestamp = "2026-12-09 16:05";
    a3.actor = "Admin";
    a3.undoable = false;
    a3.isSample = true;

    activityStack_.push(a1);
    activityStack_.push(a2);
    activityStack_.push(a3);
}

OperationResult CampusService::validateItemFields(const Item& item) const {
    if (!isValidIdToken(item.id)) {
        return {false, "Invalid Item ID. Use 1-24 letters, digits, '-' or '_' (no spaces)."};
    }
    if (item.name.empty()) {
        return {false, "Item name cannot be empty."};
    }
    if (item.category.empty()) {
        return {false, "Item category is required."};
    }
    if (item.location.empty()) {
        return {false, "Campus location cannot be empty."};
    }
    if (!isValidDate(item.reportDate)) {
        return {false, "Invalid report date. Use YYYY-MM-DD format."};
    }
    if (item.type != "Lost" && item.type != "Found") {
        return {false, "Item type must be 'Lost' or 'Found'."};
    }
    if (item.status != "Active" && item.status != "Claimed" && item.status != "Returned") {
        return {false, "Item status must be 'Active', 'Claimed', or 'Returned'."};
    }
    if (item.reporterName.empty()) {
        return {false, "Reporter name cannot be empty."};
    }
    if (item.reporterContact.empty()) {
        return {false, "Reporter contact cannot be empty."};
    }
    return {true, "Valid"};
}

OperationResult CampusService::addItem(const Item& item, const std::string& actor, bool insertAtBeginning) {
    OperationResult val = validateItemFields(item);
    if (!val.success) {
        return val;
    }
    if (items_.searchById(item.id) != nullptr) {
        return {false, "Duplicate Item ID '" + item.id + "'. Please use a unique ID."};
    }

    if (insertAtBeginning) {
        items_.insertAtBeginning(item);
    } else {
        items_.insertAtEnd(item);
    }
    bstIndex_.insert(item.id, item.name);
    avlIndex_.insert(item.id, item.name);

    ActionRecord rec;
    rec.actionType = ActionType::AddItem;
    rec.description = "Added " + item.type + " item " + item.id + " (" + item.name + ")";
    rec.timestamp = currentTimestampStr();
    rec.actor = actor;
    rec.undoable = true;
    rec.hasAfterItem = true;
    rec.afterItem = item;
    rec.isSample = item.isSample;
    activityStack_.push(rec);

    OperationResult saveRes = saveAll();
    if (!saveRes.success) {
        return saveRes;
    }
    return {true, "Item " + item.id + " added and indexed in Linked List, BST, and AVL Tree."};
}

OperationResult CampusService::updateItem(const Item& updatedItem, const std::string& actor) {
    OperationResult val = validateItemFields(updatedItem);
    if (!val.success) {
        return val;
    }
    const Item* existing = items_.searchById(updatedItem.id);
    if (existing == nullptr) {
        return {false, "Item '" + updatedItem.id + "' was not found in the repository."};
    }

    Item beforeSnapshot = *existing;
    if (!items_.updateById(updatedItem.id, updatedItem)) {
        return {false, "Failed to update item '" + updatedItem.id + "'."};
    }
    // Synchronize labels inside BST and AVL indexes
    bstIndex_.insert(updatedItem.id, updatedItem.name);
    avlIndex_.insert(updatedItem.id, updatedItem.name);

    ActionRecord rec;
    rec.actionType = ActionType::UpdateItem;
    rec.description = "Updated item " + updatedItem.id + " (" + updatedItem.name + ")";
    rec.timestamp = currentTimestampStr();
    rec.actor = actor;
    rec.undoable = true;
    rec.hasBeforeItem = true;
    rec.beforeItem = beforeSnapshot;
    rec.hasAfterItem = true;
    rec.afterItem = updatedItem;
    rec.isSample = updatedItem.isSample;
    activityStack_.push(rec);

    OperationResult saveRes = saveAll();
    if (!saveRes.success) {
        return saveRes;
    }
    return {true, "Item " + updatedItem.id + " updated across repository and tree indexes."};
}

OperationResult CampusService::deleteItem(const std::string& itemId, const std::string& actor) {
    const Item* existing = items_.searchById(itemId);
    if (existing == nullptr) {
        return {false, "Item '" + itemId + "' was not found."};
    }

    Item beforeSnapshot = *existing;
    if (!items_.deleteById(itemId)) {
        return {false, "Failed to delete item '" + itemId + "'."};
    }
    const std::string bstCase = bstIndex_.remove(itemId);
    avlIndex_.remove(itemId);

    ActionRecord rec;
    rec.actionType = ActionType::DeleteItem;
    rec.description = "Deleted item " + itemId + " (" + beforeSnapshot.name + ") [BST Case: " + bstCase + "]";
    rec.timestamp = currentTimestampStr();
    rec.actor = actor;
    rec.undoable = true;
    rec.hasBeforeItem = true;
    rec.beforeItem = beforeSnapshot;
    rec.isSample = beforeSnapshot.isSample;
    activityStack_.push(rec);

    OperationResult saveRes = saveAll();
    if (!saveRes.success) {
        return saveRes;
    }
    return {true, "Item " + itemId + " deleted (BST deletion case: " + bstCase + ")."};
}

const Item* CampusService::findItemById(const std::string& itemId) const {
    return items_.searchById(itemId);
}

dsa::DynamicArray<Item> CampusService::getAllItems() const {
    return items_.toArray();
}

dsa::DynamicArray<Item> CampusService::filterAndSortItems(
    const std::string& typeFilter,
    const std::string& categoryFilter,
    const std::string& statusFilter,
    const std::string& originFilter,
    const std::string& searchQuery,
    dsa::SortField sortField,
    bool ascending,
    dsa::SortAlgorithm sortAlgo,
    int& searchComparisonsOut,
    int& sortComparisonsOut,
    int& sortSwapsOut) const {

    dsa::DynamicArray<Item> all = items_.toArray();
    dsa::DynamicArray<Item> searched =
        dsa::Searching::linearSearchByQuery(all, searchQuery, searchComparisonsOut);

    dsa::DynamicArray<Item> filtered(searched.size() > 0 ? searched.size() : 8);
    for (int i = 0; i < searched.size(); ++i) {
        const Item& item = searched[i];
        if (!typeFilter.empty() && typeFilter != "All" && item.type != typeFilter) {
            continue;
        }
        if (!categoryFilter.empty() && categoryFilter != "All" && item.category != categoryFilter) {
            continue;
        }
        if (!statusFilter.empty() && statusFilter != "All" && item.status != statusFilter) {
            continue;
        }
        if (originFilter == "Sample Only" && !item.isSample) {
            continue;
        }
        if (originFilter == "User Entered" && item.isSample) {
            continue;
        }
        filtered.pushBack(item);
    }

    sortComparisonsOut = 0;
    sortSwapsOut = 0;
    if (filtered.size() > 1) {
        if (sortAlgo == dsa::SortAlgorithm::BubbleSort) {
            dsa::Sorting::bubbleSort(filtered, sortField, ascending, sortComparisonsOut, sortSwapsOut);
        } else {
            dsa::Sorting::selectionSort(filtered, sortField, ascending, sortComparisonsOut, sortSwapsOut);
        }
    }
    return filtered;
}

bool CampusService::compareIdSearch(const std::string& id,
                                    int& linearComparisons,
                                    int& bstComparisons,
                                    Item& foundItem) const {
    dsa::DynamicArray<Item> arr = items_.toArray();
    const int idx = dsa::Searching::linearSearchById(arr, id, linearComparisons);
    const bool bstFound = dsa::Searching::bstSearchById(bstIndex_, items_, id, bstComparisons, foundItem);
    return (idx >= 0) && bstFound;
}

dsa::DynamicArray<MatchResult> CampusService::findSmartMatches(const Item& target, int minScore) const {
    dsa::DynamicArray<Item> all = items_.toArray();
    return SmartMatcher::findMatches(target, all, minScore);
}

OperationResult CampusService::submitClaim(Claim claim) {
    if (!isValidIdToken(claim.claimId)) {
        return {false, "Invalid Claim ID format."};
    }
    if (claim.itemId.empty()) {
        return {false, "Target Item ID is required."};
    }
    const Item* targetItem = items_.searchById(claim.itemId);
    if (targetItem == nullptr) {
        return {false, "Target item '" + claim.itemId + "' does not exist."};
    }
    if (targetItem->type != "Found") {
        return {false, "Claims can only be submitted for Found items."};
    }
    if (targetItem->status != "Active") {
        return {false, "Item '" + claim.itemId + "' is already '" + targetItem->status + "' and cannot be claimed."};
    }
    if (claim.claimantName.empty() || claim.claimantId.empty() ||
        claim.contact.empty() || claim.proofDescription.empty()) {
        return {false, "All claimant fields (Name, Student ID, Contact, Proof of Ownership) are required."};
    }
    if (!isValidDate(claim.submitDate)) {
        return {false, "Invalid submission date. Use YYYY-MM-DD format."};
    }

    for (int i = 0; i < allClaims_.size(); ++i) {
        if (allClaims_[i].claimId == claim.claimId) {
            return {false, "Duplicate Claim ID '" + claim.claimId + "'."};
        }
        if (allClaims_[i].itemId == claim.itemId &&
            allClaims_[i].claimantId == claim.claimantId &&
            allClaims_[i].status == "Pending") {
            return {false, "You already have a pending claim for item " + claim.itemId + "."};
        }
    }

    claim.status = "Pending";
    allClaims_.pushBack(claim);
    pendingClaimsQueue_.enqueue(claim);

    ActionRecord rec;
    rec.actionType = ActionType::SubmitClaim;
    rec.description = "Submitted claim " + claim.claimId + " for " + claim.itemId +
                      " by " + claim.claimantName + " (Enqueued FIFO)";
    rec.timestamp = currentTimestampStr();
    rec.actor = "Student";
    rec.undoable = false;
    rec.isSample = claim.isSample;
    activityStack_.push(rec);

    OperationResult saveRes = saveAll();
    if (!saveRes.success) {
        return saveRes;
    }
    return {true, "Claim " + claim.claimId + " submitted and added to FIFO queue (position #" +
                  std::to_string(pendingClaimsQueue_.size()) + ")."};
}

OperationResult CampusService::processNextClaim(bool approve, const std::string& adminNote,
                                                const std::string& actor) {
    if (pendingClaimsQueue_.isEmpty()) {
        return {false, "Pending claims FIFO queue is empty. No claims to process."};
    }

    Claim dequeued = pendingClaimsQueue_.dequeue();
    const Item* itemPtr = items_.searchById(dequeued.itemId);

    if (approve) {
        if (itemPtr == nullptr) {
            dequeued.status = "Rejected";
            dequeued.adminNote = "Auto-rejected: referenced item no longer exists.";
            approve = false;
        } else if (itemPtr->status != "Active") {
            dequeued.status = "Rejected";
            dequeued.adminNote = "Item already " + itemPtr->status + ". " + adminNote;
            approve = false;
        } else {
            dequeued.status = "Approved";
            dequeued.adminNote = adminNote.empty() ? "Ownership verified and approved." : adminNote;
            Item updatedItem = *itemPtr;
            updatedItem.status = "Claimed";
            items_.updateById(updatedItem.id, updatedItem);
        }
    } else {
        dequeued.status = "Rejected";
        dequeued.adminNote = adminNote.empty() ? "Insufficient ownership proof." : adminNote;
    }

    for (int i = 0; i < allClaims_.size(); ++i) {
        if (allClaims_[i].claimId == dequeued.claimId) {
            allClaims_[i] = dequeued;
            break;
        }
    }

    ActionRecord rec;
    rec.actionType = approve ? ActionType::ApproveClaim : ActionType::RejectClaim;
    rec.description = std::string(approve ? "Approved" : "Rejected") + " claim " +
                      dequeued.claimId + " for " + dequeued.itemId + " (FIFO dequeue)";
    rec.timestamp = currentTimestampStr();
    rec.actor = actor;
    rec.undoable = false;
    rec.isSample = dequeued.isSample;
    activityStack_.push(rec);

    OperationResult saveRes = saveAll();
    if (!saveRes.success) {
        return saveRes;
    }

    if (dequeued.status == "Approved") {
        return {true, "Approved claim " + dequeued.claimId + ". Item " + dequeued.itemId + " marked Claimed."};
    }
    return {true, "Rejected claim " + dequeued.claimId + " (" + dequeued.adminNote + ")."};
}

OperationResult CampusService::markClaimItemReturned(const std::string& claimId, const std::string& actor) {
    int foundIdx = -1;
    for (int i = 0; i < allClaims_.size(); ++i) {
        if (allClaims_[i].claimId == claimId) {
            foundIdx = i;
            break;
        }
    }
    if (foundIdx < 0) {
        return {false, "Claim '" + claimId + "' not found."};
    }
    if (allClaims_[foundIdx].status != "Approved") {
        return {false, "Only Approved claims can be marked as Returned (current status: " +
                       allClaims_[foundIdx].status + ")."};
    }

    allClaims_[foundIdx].status = "Returned";
    const Item* itemPtr = items_.searchById(allClaims_[foundIdx].itemId);
    if (itemPtr != nullptr) {
        Item updated = *itemPtr;
        updated.status = "Returned";
        items_.updateById(updated.id, updated);
    }

    ActionRecord rec;
    rec.actionType = ActionType::MarkReturned;
    rec.description = "Marked claim " + claimId + " & item " + allClaims_[foundIdx].itemId + " as Returned";
    rec.timestamp = currentTimestampStr();
    rec.actor = actor;
    rec.undoable = false;
    rec.isSample = allClaims_[foundIdx].isSample;
    activityStack_.push(rec);

    OperationResult saveRes = saveAll();
    if (!saveRes.success) {
        return saveRes;
    }
    return {true, "Item " + allClaims_[foundIdx].itemId + " handed over and marked Returned."};
}

dsa::DynamicArray<Claim> CampusService::getAllClaims() const {
    return allClaims_;
}

dsa::DynamicArray<Claim> CampusService::getPendingClaims() const {
    return pendingClaimsQueue_.toArray();
}

bool CampusService::peekNextPendingClaim(Claim& outClaim) const {
    if (pendingClaimsQueue_.isEmpty()) {
        return false;
    }
    outClaim = pendingClaimsQueue_.front();
    return true;
}

int CampusService::getClaimQueuePosition(const std::string& claimId) const {
    dsa::DynamicArray<Claim> pending = pendingClaimsQueue_.toArray();
    for (int i = 0; i < pending.size(); ++i) {
        if (pending[i].claimId == claimId) {
            return i + 1;
        }
    }
    return -1;
}

OperationResult CampusService::undoLastAction() {
    if (activityStack_.isEmpty()) {
        return {false, "Activity stack is empty. Nothing to undo."};
    }

    const ActionRecord& top = activityStack_.peek();
    if (!top.undoable) {
        return {false, "Top stack action ('" + top.description +
                       "') is non-undoable. Only Add, Update, and Delete Item actions can be undone."};
    }

    ActionRecord popped = activityStack_.pop();
    std::string outcomeMsg;

    if (popped.actionType == ActionType::AddItem && popped.hasAfterItem) {
        const std::string id = popped.afterItem.id;
        items_.deleteById(id);
        bstIndex_.remove(id);
        avlIndex_.remove(id);
        outcomeMsg = "Undid AddItem: removed " + id + " from repository and tree indexes.";
    } else if (popped.actionType == ActionType::UpdateItem && popped.hasBeforeItem) {
        items_.updateById(popped.beforeItem.id, popped.beforeItem);
        bstIndex_.insert(popped.beforeItem.id, popped.beforeItem.name);
        avlIndex_.insert(popped.beforeItem.id, popped.beforeItem.name);
        outcomeMsg = "Undid UpdateItem: restored previous state of " + popped.beforeItem.id + ".";
    } else if (popped.actionType == ActionType::DeleteItem && popped.hasBeforeItem) {
        if (items_.searchById(popped.beforeItem.id) != nullptr) {
            return {false, "Cannot undo delete: an item with ID " + popped.beforeItem.id + " already exists."};
        }
        items_.insertAtEnd(popped.beforeItem);
        bstIndex_.insert(popped.beforeItem.id, popped.beforeItem.name);
        avlIndex_.insert(popped.beforeItem.id, popped.beforeItem.name);
        outcomeMsg = "Undid DeleteItem: restored " + popped.beforeItem.id + " (" + popped.beforeItem.name + ").";
    } else {
        return {false, "Action record lacked sufficient snapshot state to reverse."};
    }

    OperationResult saveRes = saveAll();
    if (!saveRes.success) {
        return saveRes;
    }
    return {true, outcomeMsg};
}

dsa::DynamicArray<ActionRecord> CampusService::getActivityHistory() const {
    return activityStack_.toArray();
}

bool CampusService::peekTopActivity(ActionRecord& outRecord) const {
    if (activityStack_.isEmpty()) {
        return false;
    }
    outRecord = activityStack_.peek();
    return true;
}

std::string CampusService::generateNextItemId() const {
    int maxNum = 1000;
    dsa::DynamicArray<Item> all = items_.toArray();
    for (int i = 0; i < all.size(); ++i) {
        const std::string& id = all[i].id;
        if (id.rfind("ITM-", 0) == 0 && id.size() > 4) {
            const int num = std::atoi(id.substr(4).c_str());
            if (num > maxNum) {
                maxNum = num;
            }
        }
    }
    return "ITM-" + std::to_string(maxNum + 1);
}

std::string CampusService::generateNextClaimId() const {
    int maxNum = 2000;
    for (int i = 0; i < allClaims_.size(); ++i) {
        const std::string& id = allClaims_[i].claimId;
        if (id.rfind("CLM-", 0) == 0 && id.size() > 4) {
            const int num = std::atoi(id.substr(4).c_str());
            if (num > maxNum) {
                maxNum = num;
            }
        }
    }
    return "CLM-" + std::to_string(maxNum + 1);
}

DashboardStats CampusService::getDashboardStats() const {
    DashboardStats stats;
    dsa::DynamicArray<Item> all = items_.toArray();
    stats.totalItems = all.size();
    for (int i = 0; i < all.size(); ++i) {
        const Item& item = all[i];
        if (item.type == "Lost") {
            ++stats.totalLost;
            if (item.status == "Active") ++stats.activeLost;
        } else {
            ++stats.totalFound;
            if (item.status == "Active") ++stats.activeFound;
        }
        if (item.status == "Claimed") ++stats.claimedItems;
        if (item.status == "Returned") ++stats.returnedItems;
        if (item.isSample) ++stats.sampleItems;
        else ++stats.userItems;
    }

    stats.totalClaims = allClaims_.size();
    stats.pendingClaims = pendingClaimsQueue_.size();
    for (int i = 0; i < allClaims_.size(); ++i) {
        if (allClaims_[i].status == "Approved") ++stats.approvedClaims;
        else if (allClaims_[i].status == "Rejected") ++stats.rejectedClaims;
    }
    stats.activityCount = activityStack_.size();
    return stats;
}

} // namespace campus::services
