#pragma once

#include <string>

namespace campus {

/**
 * @brief Represents an ownership claim submitted for a Found (or active) item.
 *
 * Pending claims enter a custom FIFO Queue so administrators review them
 * strictly in first-come, first-served order. All claims are also retained
 * in a DynamicArray so students and admins can track full claim history.
 */
struct Claim {
    std::string claimId;          // Unique ID, e.g., "CLM-2001"
    std::string itemId;           // Target item ID, e.g., "ITM-1002"
    std::string claimantName;     // Name of the student submitting the claim
    std::string claimantId;       // University Roll No / Student ID
    std::string contact;          // Email or phone
    std::string proofDescription; // Specific details proving ownership
    std::string submitDate;       // ISO date "YYYY-MM-DD"
    std::string status;           // "Pending", "Approved", "Rejected", "Returned"
    std::string adminNote;        // Optional decision note from administrator
    bool isSample = false;        // True for demo records, false for user-created claims
};

} // namespace campus
