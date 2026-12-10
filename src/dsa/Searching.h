#pragma once

#include "../models/Item.h"
#include "BST.h"
#include "DynamicArray.h"
#include "LinkedList.h"
#include <cctype>
#include <string>

namespace campus::dsa {

/**
 * @brief Manual searching algorithms: Linear Search and BST Search.
 *
 * Counts exact key comparisons so the GUI and DSA Lab can compare O(n)
 * linear scanning against O(h) Binary Search Tree lookup.
 */
class Searching {
public:
    static std::string toLower(const std::string& text) {
        std::string out = text;
        for (char& ch : out) {
            ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        }
        return out;
    }

    static bool containsIgnoreCase(const std::string& haystack, const std::string& needle) {
        if (needle.empty()) {
            return true;
        }
        return toLower(haystack).find(toLower(needle)) != std::string::npos;
    }

    // Linear Search by exact Item ID across a DynamicArray snapshot (O(n)).
    static int linearSearchById(const DynamicArray<Item>& items, const std::string& id,
                                int& comparisonsOut) {
        comparisonsOut = 0;
        const std::string target = toLower(id);
        for (int i = 0; i < items.size(); ++i) {
            ++comparisonsOut;
            if (toLower(items[i].id) == target) {
                return i;
            }
        }
        return -1;
    }

    // Linear Search filtering across ID, name, category, location, and description.
    static DynamicArray<Item> linearSearchByQuery(const DynamicArray<Item>& items,
                                                  const std::string& query,
                                                  int& comparisonsOut) {
        comparisonsOut = 0;
        DynamicArray<Item> matches;
        for (int i = 0; i < items.size(); ++i) {
            ++comparisonsOut;
            const Item& item = items[i];
            if (containsIgnoreCase(item.id, query) ||
                containsIgnoreCase(item.name, query) ||
                containsIgnoreCase(item.category, query) ||
                containsIgnoreCase(item.location, query) ||
                containsIgnoreCase(item.description, query)) {
                matches.pushBack(item);
            }
        }
        return matches;
    }

    // BST Search by exact Item ID (O(h)), retrieving full record from the LinkedList.
    static bool bstSearchById(const BinarySearchTree& bst,
                              const SinglyLinkedList<Item>& repository,
                              const std::string& id,
                              int& comparisonsOut,
                              Item& outItem) {
        comparisonsOut = 0;
        if (!bst.search(id, &comparisonsOut)) {
            return false;
        }
        const Item* found = repository.searchById(id);
        if (found == nullptr) {
            return false;
        }
        outItem = *found;
        return true;
    }
};

} // namespace campus::dsa
