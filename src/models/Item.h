#pragma once

#include <string>

namespace campus {

/**
 * @brief Represents a single Lost or Found campus item record.
 *
 * Stored primarily inside the custom SinglyLinkedList repository and
 * indexed by itemId in the custom BST and AVL Tree.
 */
struct Item {
    std::string id;              // Unique ID, e.g., "ITM-1001"
    std::string name;            // Short title, e.g., "HP Pavilion Laptop"
    std::string category;        // Electronics, ID Cards, Books, Accessories, Keys, Clothing, Other
    std::string description;     // Detailed features, color, stickers, serial hints
    std::string location;        // Campus location, e.g., "Central Library 2nd Floor"
    std::string reportDate;      // ISO date string "YYYY-MM-DD"
    std::string type;            // "Lost" or "Found"
    std::string status;          // "Active", "Claimed", or "Returned"
    std::string reporterName;    // Student or staff who reported it
    std::string reporterContact; // Email or phone number
    bool isSample = false;       // True for pre-loaded demo data, false for user-entered records

    bool isValid() const {
        return !id.empty() && !name.empty() && !category.empty() &&
               !location.empty() && !reportDate.empty() &&
               (type == "Lost" || type == "Found") &&
               (status == "Active" || status == "Claimed" || status == "Returned");
    }
};

} // namespace campus
