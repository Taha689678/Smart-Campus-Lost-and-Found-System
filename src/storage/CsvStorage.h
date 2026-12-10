#pragma once

#include "../dsa/DynamicArray.h"
#include "../dsa/LinkedList.h"
#include "../dsa/Queue.h"
#include "../dsa/Stack.h"
#include "../models/ActionRecord.h"
#include "../models/Claim.h"
#include "../models/Item.h"
#include <string>

namespace campus::storage {

struct LoadResult {
    bool success = true;
    bool fileMissing = false;
    int loadedCount = 0;
    int skippedMalformed = 0;
    std::string message;
};

/**
 * @brief Handles local CSV persistence for items, claims, and activity history.
 *
 * Implements RFC-4180 compliant quoting/escaping so commas, double-quotes,
 * and special characters never corrupt stored records.
 */
class CsvStorage {
public:
    explicit CsvStorage(const std::string& dataDir = "data");

    const std::string& dataDirectory() const { return dataDir_; }
    void setDataDirectory(const std::string& dir) { dataDir_ = dir; }

    static dsa::DynamicArray<std::string> parseCsvLine(const std::string& line);
    static std::string toCsvLine(const dsa::DynamicArray<std::string>& fields);
    static std::string escapeField(const std::string& field);

    LoadResult loadItems(dsa::SinglyLinkedList<Item>& outItems) const;
    bool saveItems(const dsa::SinglyLinkedList<Item>& items, std::string& errorOut) const;

    LoadResult loadClaims(dsa::DynamicArray<Claim>& outAllClaims,
                          dsa::CustomQueue<Claim>& outPendingQueue) const;
    bool saveClaims(const dsa::DynamicArray<Claim>& allClaims, std::string& errorOut) const;

    LoadResult loadActivities(dsa::CustomStack<ActionRecord>& outStack) const;
    bool saveActivities(const dsa::CustomStack<ActionRecord>& stack, std::string& errorOut) const;

private:
    std::string dataDir_;

    bool ensureDirectoryExists(std::string& errorOut) const;
    static std::string serializeItemCompact(const Item& item);
    static bool deserializeItemCompact(const std::string& encoded, Item& outItem);
};

} // namespace campus::storage
