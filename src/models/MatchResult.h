#pragma once

#include "../dsa/DynamicArray.h"
#include "Item.h"
#include <string>

namespace campus {

/**
 * @brief Result produced by the Rule-Based Smart Matching engine.
 *
 * Uses transparent, deterministic scoring rules (name, category, keywords,
 * location, and date proximity) and lists every reason that contributed.
 */
struct MatchResult {
    Item candidateItem;
    int score = 0; // 0 to 100
    dsa::DynamicArray<std::string> reasons;
};

} // namespace campus
