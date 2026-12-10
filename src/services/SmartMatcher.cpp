#include "SmartMatcher.h"
#include "../dsa/Searching.h"

#include <cctype>
#include <cmath>
#include <cstdlib>

namespace campus::services {

bool SmartMatcher::isStopWord(const std::string& word) {
    static const char* kStopWords[] = {
        "the", "and", "with", "for", "from", "near", "that", "this",
        "was", "were", "are", "have", "has", "lost", "found", "item",
        "inside", "outside", "around", "color", "colored"
    };
    for (const char* sw : kStopWords) {
        if (word == sw) {
            return true;
        }
    }
    return false;
}

bool SmartMatcher::containsToken(const dsa::DynamicArray<std::string>& list, const std::string& token) {
    for (int i = 0; i < list.size(); ++i) {
        if (list[i] == token) {
            return true;
        }
    }
    return false;
}

dsa::DynamicArray<std::string> SmartMatcher::tokenize(const std::string& text) {
    dsa::DynamicArray<std::string> tokens;
    std::string current;
    for (char ch : text) {
        if (std::isalnum(static_cast<unsigned char>(ch))) {
            current.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
        } else if (!current.empty()) {
            if (current.size() >= 2 && !isStopWord(current) && !containsToken(tokens, current)) {
                tokens.pushBack(current);
            }
            current.clear();
        }
    }
    if (!current.empty() && current.size() >= 2 && !isStopWord(current) && !containsToken(tokens, current)) {
        tokens.pushBack(current);
    }
    return tokens;
}

long SmartMatcher::dateToDays(const std::string& dateStr) {
    if (dateStr.size() != 10 || dateStr[4] != '-' || dateStr[7] != '-') {
        return -1;
    }
    const int year = std::atoi(dateStr.substr(0, 4).c_str());
    const int month = std::atoi(dateStr.substr(5, 2).c_str());
    const int day = std::atoi(dateStr.substr(8, 2).c_str());
    if (year < 2000 || month < 1 || month > 12 || day < 1 || day > 31) {
        return -1;
    }
    // Simple civil day count approximation sufficient for proximity rules
    return static_cast<long>(year) * 365L + static_cast<long>(month) * 30L + static_cast<long>(day);
}

MatchResult SmartMatcher::scorePair(const Item& a, const Item& b) {
    MatchResult result;
    result.candidateItem = b;
    int score = 0;

    // 1. Item Name Similarity (max 35 pts)
    const std::string nameA = dsa::Searching::toLower(a.name);
    const std::string nameB = dsa::Searching::toLower(b.name);
    if (!nameA.empty() && nameA == nameB) {
        score += 35;
        result.reasons.pushBack("Exact item name match (+35)");
    } else if (!nameA.empty() && !nameB.empty() &&
               (nameA.find(nameB) != std::string::npos || nameB.find(nameA) != std::string::npos)) {
        score += 25;
        result.reasons.pushBack("Item name phrase overlap (+25)");
    } else {
        dsa::DynamicArray<std::string> tokensA = tokenize(a.name);
        dsa::DynamicArray<std::string> tokensB = tokenize(b.name);
        int sharedName = 0;
        std::string matchedWords;
        for (int i = 0; i < tokensA.size(); ++i) {
            if (containsToken(tokensB, tokensA[i])) {
                ++sharedName;
                if (!matchedWords.empty()) matchedWords += ", ";
                matchedWords += tokensA[i];
            }
        }
        if (sharedName > 0) {
            int pts = sharedName * 12;
            if (pts > 28) pts = 28;
            score += pts;
            result.reasons.pushBack("Shared name keyword(s): " + matchedWords + " (+" + std::to_string(pts) + ")");
        }
    }

    // 2. Category Match (25 pts)
    if (!a.category.empty() &&
        dsa::Searching::toLower(a.category) == dsa::Searching::toLower(b.category)) {
        score += 25;
        result.reasons.pushBack("Same category '" + b.category + "' (+25)");
    }

    // 3. Description Keywords (max 20 pts)
    dsa::DynamicArray<std::string> descA = tokenize(a.description + " " + a.name);
    dsa::DynamicArray<std::string> descB = tokenize(b.description + " " + b.name);
    int sharedKeywords = 0;
    std::string kwList;
    for (int i = 0; i < descA.size(); ++i) {
        if (containsToken(descB, descA[i])) {
            ++sharedKeywords;
            if (!kwList.empty()) kwList += ", ";
            kwList += descA[i];
        }
    }
    if (sharedKeywords > 0) {
        int pts = sharedKeywords * 6;
        if (pts > 20) pts = 20;
        score += pts;
        result.reasons.pushBack("Description keyword overlap [" + kwList + "] (+" + std::to_string(pts) + ")");
    }

    // 4. Location Overlap (max 12 pts)
    const std::string locA = dsa::Searching::toLower(a.location);
    const std::string locB = dsa::Searching::toLower(b.location);
    if (!locA.empty() && locA == locB) {
        score += 12;
        result.reasons.pushBack("Exact campus location match (+12)");
    } else {
        dsa::DynamicArray<std::string> locTokA = tokenize(a.location);
        dsa::DynamicArray<std::string> locTokB = tokenize(b.location);
        int sharedLoc = 0;
        std::string locWords;
        for (int i = 0; i < locTokA.size(); ++i) {
            if (containsToken(locTokB, locTokA[i])) {
                ++sharedLoc;
                if (!locWords.empty()) locWords += ", ";
                locWords += locTokA[i];
            }
        }
        if (sharedLoc > 0) {
            score += 8;
            result.reasons.pushBack("Nearby campus location (" + locWords + ") (+8)");
        }
    }

    // 5. Report Date Proximity (max 8 pts)
    const long dA = dateToDays(a.reportDate);
    const long dB = dateToDays(b.reportDate);
    if (dA > 0 && dB > 0) {
        const long diff = std::abs(dA - dB);
        if (diff <= 2) {
            score += 8;
            result.reasons.pushBack("Reported within " + std::to_string(diff) + " day(s) (+8)");
        } else if (diff <= 7) {
            score += 5;
            result.reasons.pushBack("Reported within " + std::to_string(diff) + " days (+5)");
        } else if (diff <= 14) {
            score += 2;
            result.reasons.pushBack("Reported within 2 weeks (+2)");
        }
    }

    if (score > 100) {
        score = 100;
    }
    result.score = score;
    return result;
}

dsa::DynamicArray<MatchResult> SmartMatcher::findMatches(
    const Item& target,
    const dsa::DynamicArray<Item>& allItems,
    int minimumScore) {
    dsa::DynamicArray<MatchResult> matches;
    const std::string wantedType = (target.type == "Lost") ? "Found" : "Lost";

    for (int i = 0; i < allItems.size(); ++i) {
        const Item& candidate = allItems[i];
        if (candidate.id == target.id) {
            continue;
        }
        if (candidate.type != wantedType) {
            continue;
        }
        if (candidate.status == "Returned") {
            continue;
        }
        MatchResult res = scorePair(target, candidate);
        if (res.score >= minimumScore) {
            matches.pushBack(res);
        }
    }

    // Manual selection sort by descending match score
    for (int i = 0; i < matches.size() - 1; ++i) {
        int best = i;
        for (int j = i + 1; j < matches.size(); ++j) {
            if (matches[j].score > matches[best].score) {
                best = j;
            }
        }
        if (best != i) {
            MatchResult tmp = matches[i];
            matches[i] = matches[best];
            matches[best] = tmp;
        }
    }

    return matches;
}

} // namespace campus::services
