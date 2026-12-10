#include "CsvStorage.h"

#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

namespace campus::storage {

CsvStorage::CsvStorage(const std::string& dataDir) : dataDir_(dataDir) {}

bool CsvStorage::ensureDirectoryExists(std::string& errorOut) const {
    std::error_code ec;
    if (fs::exists(dataDir_, ec)) {
        if (!fs::is_directory(dataDir_, ec)) {
            errorOut = "Data path exists but is not a directory: " + dataDir_;
            return false;
        }
        return true;
    }
    if (!fs::create_directories(dataDir_, ec)) {
        errorOut = "Failed to create data directory '" + dataDir_ + "': " + ec.message();
        return false;
    }
    return true;
}

std::string CsvStorage::escapeField(const std::string& field) {
    bool needsQuotes = false;
    std::string escaped;
    escaped.reserve(field.size() + 4);
    for (char ch : field) {
        if (ch == '"' || ch == ',' || ch == '\n' || ch == '\r') {
            needsQuotes = true;
        }
        if (ch == '"') {
            escaped += "\"\"";
        } else if (ch == '\n') {
            escaped += "\\n";
        } else if (ch == '\r') {
            // Strip CR for portable single-line CSV records
        } else {
            escaped.push_back(ch);
        }
    }
    if (needsQuotes) {
        return "\"" + escaped + "\"";
    }
    return escaped;
}

std::string CsvStorage::toCsvLine(const dsa::DynamicArray<std::string>& fields) {
    std::string line;
    for (int i = 0; i < fields.size(); ++i) {
        if (i > 0) {
            line.push_back(',');
        }
        line += escapeField(fields[i]);
    }
    return line;
}

dsa::DynamicArray<std::string> CsvStorage::parseCsvLine(const std::string& line) {
    dsa::DynamicArray<std::string> fields(12);
    std::string current;
    bool inQuotes = false;

    for (size_t i = 0; i < line.size(); ++i) {
        const char ch = line[i];
        if (ch == '\r') {
            continue;
        }
        if (inQuotes) {
            if (ch == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    current.push_back('"');
                    ++i;
                } else {
                    inQuotes = false;
                }
            } else {
                current.push_back(ch);
            }
        } else {
            if (ch == '"') {
                inQuotes = true;
            } else if (ch == ',') {
                fields.pushBack(current);
                current.clear();
            } else {
                current.push_back(ch);
            }
        }
    }
    fields.pushBack(current);

    // Restore escaped newline sequences
    for (int i = 0; i < fields.size(); ++i) {
        std::string& f = fields[i];
        std::string restored;
        restored.reserve(f.size());
        for (size_t k = 0; k < f.size(); ++k) {
            if (f[k] == '\\' && k + 1 < f.size() && f[k + 1] == 'n') {
                restored.push_back('\n');
                ++k;
            } else {
                restored.push_back(f[k]);
            }
        }
        f = restored;
    }
    return fields;
}

LoadResult CsvStorage::loadItems(dsa::SinglyLinkedList<Item>& outItems) const {
    LoadResult result;
    outItems.clear();

    const fs::path filePath = fs::path(dataDir_) / "items.csv";
    if (!fs::exists(filePath)) {
        result.fileMissing = true;
        result.message = "items.csv not found; starting cleanly.";
        return result;
    }

    std::ifstream in(filePath);
    if (!in.is_open()) {
        result.success = false;
        result.message = "Unable to open items.csv for reading.";
        return result;
    }

    std::string line;
    bool firstLine = true;
    while (std::getline(in, line)) {
        if (line.empty()) {
            continue;
        }
        if (firstLine) {
            firstLine = false;
            if (line.rfind("id,name,category", 0) == 0) {
                continue;
            }
        }

        dsa::DynamicArray<std::string> cols = parseCsvLine(line);
        if (cols.size() < 11) {
            ++result.skippedMalformed;
            continue;
        }

        Item item;
        item.id = cols[0];
        item.name = cols[1];
        item.category = cols[2];
        item.description = cols[3];
        item.location = cols[4];
        item.reportDate = cols[5];
        item.type = cols[6];
        item.status = cols[7];
        item.reporterName = cols[8];
        item.reporterContact = cols[9];
        item.isSample = (cols[10] == "1" || cols[10] == "true" || cols[10] == "TRUE");

        if (!item.isValid() || outItems.searchById(item.id) != nullptr) {
            ++result.skippedMalformed;
            continue;
        }
        outItems.insertAtEnd(item);
        ++result.loadedCount;
    }

    result.message = "Loaded " + std::to_string(result.loadedCount) + " items.";
    if (result.skippedMalformed > 0) {
        result.message += " Skipped " + std::to_string(result.skippedMalformed) + " malformed/duplicate row(s).";
    }
    return result;
}

bool CsvStorage::saveItems(const dsa::SinglyLinkedList<Item>& items, std::string& errorOut) const {
    if (!ensureDirectoryExists(errorOut)) {
        return false;
    }
    const fs::path filePath = fs::path(dataDir_) / "items.csv";
    std::ofstream out(filePath, std::ios::trunc);
    if (!out.is_open()) {
        errorOut = "Failed to open '" + filePath.string() + "' for writing.";
        return false;
    }

    out << "id,name,category,description,location,reportDate,type,status,reporterName,reporterContact,isSample\n";
    dsa::DynamicArray<Item> arr = items.toArray();
    for (int i = 0; i < arr.size(); ++i) {
        const Item& item = arr[i];
        dsa::DynamicArray<std::string> row(11);
        row.pushBack(item.id);
        row.pushBack(item.name);
        row.pushBack(item.category);
        row.pushBack(item.description);
        row.pushBack(item.location);
        row.pushBack(item.reportDate);
        row.pushBack(item.type);
        row.pushBack(item.status);
        row.pushBack(item.reporterName);
        row.pushBack(item.reporterContact);
        row.pushBack(item.isSample ? "1" : "0");
        out << toCsvLine(row) << "\n";
    }

    if (!out.good()) {
        errorOut = "Write error occurred while saving items.csv.";
        return false;
    }
    return true;
}

LoadResult CsvStorage::loadClaims(dsa::DynamicArray<Claim>& outAllClaims,
                                  dsa::CustomQueue<Claim>& outPendingQueue) const {
    LoadResult result;
    outAllClaims.clear();
    outPendingQueue.clear();

    const fs::path filePath = fs::path(dataDir_) / "claims.csv";
    if (!fs::exists(filePath)) {
        result.fileMissing = true;
        result.message = "claims.csv not found; starting cleanly.";
        return result;
    }

    std::ifstream in(filePath);
    if (!in.is_open()) {
        result.success = false;
        result.message = "Unable to open claims.csv for reading.";
        return result;
    }

    std::string line;
    bool firstLine = true;
    while (std::getline(in, line)) {
        if (line.empty()) {
            continue;
        }
        if (firstLine) {
            firstLine = false;
            if (line.rfind("claimId,itemId", 0) == 0) {
                continue;
            }
        }

        dsa::DynamicArray<std::string> cols = parseCsvLine(line);
        if (cols.size() < 10) {
            ++result.skippedMalformed;
            continue;
        }

        Claim claim;
        claim.claimId = cols[0];
        claim.itemId = cols[1];
        claim.claimantName = cols[2];
        claim.claimantId = cols[3];
        claim.contact = cols[4];
        claim.proofDescription = cols[5];
        claim.submitDate = cols[6];
        claim.status = cols[7];
        claim.adminNote = cols[8];
        claim.isSample = (cols[9] == "1" || cols[9] == "true" || cols[9] == "TRUE");

        if (claim.claimId.empty() || claim.itemId.empty() || claim.claimantName.empty()) {
            ++result.skippedMalformed;
            continue;
        }
        bool duplicate = false;
        for (int i = 0; i < outAllClaims.size(); ++i) {
            if (outAllClaims[i].claimId == claim.claimId) {
                duplicate = true;
                break;
            }
        }
        if (duplicate) {
            ++result.skippedMalformed;
            continue;
        }

        outAllClaims.pushBack(claim);
        if (claim.status == "Pending") {
            outPendingQueue.enqueue(claim);
        }
        ++result.loadedCount;
    }

    result.message = "Loaded " + std::to_string(result.loadedCount) + " claims.";
    if (result.skippedMalformed > 0) {
        result.message += " Skipped " + std::to_string(result.skippedMalformed) + " malformed/duplicate row(s).";
    }
    return result;
}

bool CsvStorage::saveClaims(const dsa::DynamicArray<Claim>& allClaims, std::string& errorOut) const {
    if (!ensureDirectoryExists(errorOut)) {
        return false;
    }
    const fs::path filePath = fs::path(dataDir_) / "claims.csv";
    std::ofstream out(filePath, std::ios::trunc);
    if (!out.is_open()) {
        errorOut = "Failed to open '" + filePath.string() + "' for writing.";
        return false;
    }

    out << "claimId,itemId,claimantName,claimantId,contact,proofDescription,submitDate,status,adminNote,isSample\n";
    for (int i = 0; i < allClaims.size(); ++i) {
        const Claim& c = allClaims[i];
        dsa::DynamicArray<std::string> row(10);
        row.pushBack(c.claimId);
        row.pushBack(c.itemId);
        row.pushBack(c.claimantName);
        row.pushBack(c.claimantId);
        row.pushBack(c.contact);
        row.pushBack(c.proofDescription);
        row.pushBack(c.submitDate);
        row.pushBack(c.status);
        row.pushBack(c.adminNote);
        row.pushBack(c.isSample ? "1" : "0");
        out << toCsvLine(row) << "\n";
    }

    if (!out.good()) {
        errorOut = "Write error occurred while saving claims.csv.";
        return false;
    }
    return true;
}

std::string CsvStorage::serializeItemCompact(const Item& item) {
    dsa::DynamicArray<std::string> fields(11);
    fields.pushBack(item.id);
    fields.pushBack(item.name);
    fields.pushBack(item.category);
    fields.pushBack(item.description);
    fields.pushBack(item.location);
    fields.pushBack(item.reportDate);
    fields.pushBack(item.type);
    fields.pushBack(item.status);
    fields.pushBack(item.reporterName);
    fields.pushBack(item.reporterContact);
    fields.pushBack(item.isSample ? "1" : "0");
    return toCsvLine(fields);
}

bool CsvStorage::deserializeItemCompact(const std::string& encoded, Item& outItem) {
    if (encoded.empty()) {
        return false;
    }
    dsa::DynamicArray<std::string> cols = parseCsvLine(encoded);
    if (cols.size() < 11) {
        return false;
    }
    outItem.id = cols[0];
    outItem.name = cols[1];
    outItem.category = cols[2];
    outItem.description = cols[3];
    outItem.location = cols[4];
    outItem.reportDate = cols[5];
    outItem.type = cols[6];
    outItem.status = cols[7];
    outItem.reporterName = cols[8];
    outItem.reporterContact = cols[9];
    outItem.isSample = (cols[10] == "1");
    return outItem.isValid();
}

LoadResult CsvStorage::loadActivities(dsa::CustomStack<ActionRecord>& outStack) const {
    LoadResult result;
    outStack.clear();

    const fs::path filePath = fs::path(dataDir_) / "activity.csv";
    if (!fs::exists(filePath)) {
        result.fileMissing = true;
        result.message = "activity.csv not found; starting cleanly.";
        return result;
    }

    std::ifstream in(filePath);
    if (!in.is_open()) {
        result.success = false;
        result.message = "Unable to open activity.csv for reading.";
        return result;
    }

    // Stored from bottom to top in CSV so pushing sequentially restores exact stack order
    std::string line;
    bool firstLine = true;
    while (std::getline(in, line)) {
        if (line.empty()) {
            continue;
        }
        if (firstLine) {
            firstLine = false;
            if (line.rfind("actionType,description", 0) == 0) {
                continue;
            }
        }

        dsa::DynamicArray<std::string> cols = parseCsvLine(line);
        if (cols.size() < 10) {
            ++result.skippedMalformed;
            continue;
        }

        ActionRecord rec;
        rec.actionType = stringToActionType(cols[0]);
        rec.description = cols[1];
        rec.timestamp = cols[2];
        rec.actor = cols[3];
        rec.undoable = (cols[4] == "1");
        rec.hasBeforeItem = (cols[5] == "1");
        if (rec.hasBeforeItem) {
            if (!deserializeItemCompact(cols[6], rec.beforeItem)) {
                rec.hasBeforeItem = false;
                rec.undoable = false;
            }
        }
        rec.hasAfterItem = (cols[7] == "1");
        if (rec.hasAfterItem) {
            if (!deserializeItemCompact(cols[8], rec.afterItem)) {
                rec.hasAfterItem = false;
                rec.undoable = false;
            }
        }
        rec.isSample = (cols[9] == "1");

        outStack.push(rec);
        ++result.loadedCount;
    }

    result.message = "Loaded " + std::to_string(result.loadedCount) + " activity records.";
    return result;
}

bool CsvStorage::saveActivities(const dsa::CustomStack<ActionRecord>& stack, std::string& errorOut) const {
    if (!ensureDirectoryExists(errorOut)) {
        return false;
    }
    const fs::path filePath = fs::path(dataDir_) / "activity.csv";
    std::ofstream out(filePath, std::ios::trunc);
    if (!out.is_open()) {
        errorOut = "Failed to open '" + filePath.string() + "' for writing.";
        return false;
    }

    out << "actionType,description,timestamp,actor,undoable,hasBeforeItem,beforeItemCsv,hasAfterItem,afterItemCsv,isSample\n";
    // stack.toArray() returns top-to-bottom; write bottom-to-top so reload restores exact order
    dsa::DynamicArray<ActionRecord> arr = stack.toArray();
    for (int i = arr.size() - 1; i >= 0; --i) {
        const ActionRecord& r = arr[i];
        dsa::DynamicArray<std::string> row(10);
        row.pushBack(actionTypeToString(r.actionType));
        row.pushBack(r.description);
        row.pushBack(r.timestamp);
        row.pushBack(r.actor);
        row.pushBack(r.undoable ? "1" : "0");
        row.pushBack(r.hasBeforeItem ? "1" : "0");
        row.pushBack(r.hasBeforeItem ? serializeItemCompact(r.beforeItem) : "");
        row.pushBack(r.hasAfterItem ? "1" : "0");
        row.pushBack(r.hasAfterItem ? serializeItemCompact(r.afterItem) : "");
        row.pushBack(r.isSample ? "1" : "0");
        out << toCsvLine(row) << "\n";
    }

    if (!out.good()) {
        errorOut = "Write error occurred while saving activity.csv.";
        return false;
    }
    return true;
}

} // namespace campus::storage
