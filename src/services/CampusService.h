#pragma once

#include "../dsa/AVLTree.h"
#include "../dsa/BST.h"
#include "../dsa/DynamicArray.h"
#include "../dsa/LinkedList.h"
#include "../dsa/Queue.h"
#include "../dsa/Searching.h"
#include "../dsa/Sorting.h"
#include "../dsa/Stack.h"
#include "../models/ActionRecord.h"
#include "../models/Claim.h"
#include "../models/Item.h"
#include "../models/MatchResult.h"
#include "../storage/CsvStorage.h"
#include <string>

namespace campus::services {

struct OperationResult {
    bool success = false;
    std::string message;
};

struct DashboardStats {
    int totalItems = 0;
    int totalLost = 0;
    int totalFound = 0;
    int activeLost = 0;
    int activeFound = 0;
    int claimedItems = 0;
    int returnedItems = 0;
    int totalClaims = 0;
    int pendingClaims = 0;
    int approvedClaims = 0;
    int rejectedClaims = 0;
    int sampleItems = 0;
    int userItems = 0;
    int activityCount = 0;
};

/**
 * @brief Central business-logic service coordinating all DSA structures and CSV storage.
 *
 * Guarantees single-source-of-truth consistency:
 *   - SinglyLinkedList<Item> holds all authoritative Item records.
 *   - BinarySearchTree and AVLTree act as synchronized secondary Item ID indexes.
 *   - CustomStack<ActionRecord> tracks activity & reversible Add/Update/Delete undo.
 *   - CustomQueue<Claim> enforces strict FIFO claim processing.
 */
class CampusService {
public:
    explicit CampusService(const std::string& dataDir = "data");

    // Persistence & initialization
    OperationResult initialize(bool seedIfMissing = true);
    OperationResult saveAll();
    OperationResult resetToSampleData();

    // Validation helpers
    static bool isValidDate(const std::string& dateStr);
    static bool isValidIdToken(const std::string& id);
    static std::string currentDateStr();
    static std::string currentTimestampStr();
    static dsa::DynamicArray<std::string> categories();

    // Item CRUD (keeps LinkedList, BST, AVL, Stack, and CSV synchronized)
    OperationResult addItem(const Item& item, const std::string& actor, bool insertAtBeginning = false);
    OperationResult updateItem(const Item& updatedItem, const std::string& actor);
    OperationResult deleteItem(const std::string& itemId, const std::string& actor);

    const Item* findItemById(const std::string& itemId) const;
    dsa::DynamicArray<Item> getAllItems() const;
    dsa::DynamicArray<Item> filterAndSortItems(const std::string& typeFilter,
                                               const std::string& categoryFilter,
                                               const std::string& statusFilter,
                                               const std::string& originFilter,
                                               const std::string& searchQuery,
                                               dsa::SortField sortField,
                                               bool ascending,
                                               dsa::SortAlgorithm sortAlgo,
                                               int& searchComparisonsOut,
                                               int& sortComparisonsOut,
                                               int& sortSwapsOut) const;

    // Searching comparisons (Linear vs BST)
    bool compareIdSearch(const std::string& id,
                         int& linearComparisons,
                         int& bstComparisons,
                         Item& foundItem) const;

    // Rule-Based Smart Matching
    dsa::DynamicArray<MatchResult> findSmartMatches(const Item& target, int minScore = 15) const;

    // Claim Workflow (FIFO Queue + Claim History)
    OperationResult submitClaim(Claim claim);
    OperationResult processNextClaim(bool approve, const std::string& adminNote, const std::string& actor = "Admin");
    OperationResult markClaimItemReturned(const std::string& claimId, const std::string& actor = "Admin");
    dsa::DynamicArray<Claim> getAllClaims() const;
    dsa::DynamicArray<Claim> getPendingClaims() const;
    bool peekNextPendingClaim(Claim& outClaim) const;
    int getClaimQueuePosition(const std::string& claimId) const;

    // Activity Stack & Undo
    OperationResult undoLastAction();
    dsa::DynamicArray<ActionRecord> getActivityHistory() const;
    bool peekTopActivity(ActionRecord& outRecord) const;

    // ID Generators
    std::string generateNextItemId() const;
    std::string generateNextClaimId() const;

    // Statistics
    DashboardStats getDashboardStats() const;

    // Read-only access to underlying DSA structures for inspection & DSA Lab
    const dsa::SinglyLinkedList<Item>& itemList() const { return items_; }
    const dsa::BinarySearchTree& bstIndex() const { return bstIndex_; }
    const dsa::AVLTree& avlIndex() const { return avlIndex_; }
    const dsa::CustomStack<ActionRecord>& activityStack() const { return activityStack_; }
    const dsa::CustomQueue<Claim>& pendingQueue() const { return pendingClaimsQueue_; }
    const storage::CsvStorage& storage() const { return storage_; }

private:
    storage::CsvStorage storage_;
    dsa::SinglyLinkedList<Item> items_;
    dsa::BinarySearchTree bstIndex_;
    dsa::AVLTree avlIndex_;
    dsa::CustomStack<ActionRecord> activityStack_;
    dsa::CustomQueue<Claim> pendingClaimsQueue_;
    dsa::DynamicArray<Claim> allClaims_;

    void rebuildTreeIndexes();
    void seedSampleData();
    OperationResult validateItemFields(const Item& item) const;
};

} // namespace campus::services
