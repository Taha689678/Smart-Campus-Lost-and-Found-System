#pragma once

#include "../dsa/DynamicArray.h"
#include "../models/Item.h"
#include "../models/MatchResult.h"
#include <string>

namespace campus::services {

/**
 * @brief Rule-Based Smart Matching Engine.
 *
 * Compares a target Lost (or Found) item against opposite-type active items
 * using transparent deterministic scoring rules across:
 *   1. Item Name Similarity (max 35 pts)
 *   2. Category Match (max 25 pts)
 *   3. Description Keywords (max 20 pts)
 *   4. Campus Location Overlap (max 12 pts)
 *   5. Report Date Proximity (max 8 pts)
 */
class SmartMatcher {
public:
    static dsa::DynamicArray<MatchResult> findMatches(
        const Item& target,
        const dsa::DynamicArray<Item>& allItems,
        int minimumScore = 15);

    static MatchResult scorePair(const Item& a, const Item& b);

private:
    static dsa::DynamicArray<std::string> tokenize(const std::string& text);
    static bool isStopWord(const std::string& word);
    static bool containsToken(const dsa::DynamicArray<std::string>& list, const std::string& token);
    static long dateToDays(const std::string& dateStr);
};

} // namespace campus::services
