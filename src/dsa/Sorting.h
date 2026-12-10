#pragma once

#include "../models/Item.h"
#include "DynamicArray.h"
#include "Searching.h"
#include <string>

namespace campus::dsa {

enum class SortField {
    ById,
    ByName,
    ByDate,
    ByCategory,
    ByStatus
};

enum class SortAlgorithm {
    BubbleSort,
    SelectionSort
};

/**
 * @brief Manual sorting algorithms: Bubble Sort and Selection Sort.
 *
 * Operates directly on DynamicArray<Item> and records exact comparison and
 * swap counts for educational visualization and performance benchmarking.
 */
class Sorting {
public:
    static int compareItems(const Item& a, const Item& b, SortField field) {
        std::string lhs;
        std::string rhs;
        switch (field) {
            case SortField::ById:
                lhs = Searching::toLower(a.id);
                rhs = Searching::toLower(b.id);
                break;
            case SortField::ByName:
                lhs = Searching::toLower(a.name);
                rhs = Searching::toLower(b.name);
                break;
            case SortField::ByDate:
                lhs = a.reportDate;
                rhs = b.reportDate;
                break;
            case SortField::ByCategory:
                lhs = Searching::toLower(a.category);
                rhs = Searching::toLower(b.category);
                break;
            case SortField::ByStatus:
                lhs = Searching::toLower(a.status);
                rhs = Searching::toLower(b.status);
                break;
        }
        if (lhs < rhs) return -1;
        if (lhs > rhs) return 1;
        return 0;
    }

    static bool shouldSwap(const Item& a, const Item& b, SortField field, bool ascending) {
        const int cmp = compareItems(a, b, field);
        return ascending ? (cmp > 0) : (cmp < 0);
    }

    static void swapItems(Item& a, Item& b) {
        Item temp = a;
        a = b;
        b = temp;
    }

    // Bubble Sort: O(n^2) worst/average, O(n) best case with early-exit flag.
    static void bubbleSort(DynamicArray<Item>& items, SortField field, bool ascending,
                           int& comparisonsOut, int& swapsOut) {
        comparisonsOut = 0;
        swapsOut = 0;
        const int n = items.size();
        for (int i = 0; i < n - 1; ++i) {
            bool swappedInPass = false;
            for (int j = 0; j < n - i - 1; ++j) {
                ++comparisonsOut;
                if (shouldSwap(items[j], items[j + 1], field, ascending)) {
                    swapItems(items[j], items[j + 1]);
                    ++swapsOut;
                    swappedInPass = true;
                }
            }
            if (!swappedInPass) {
                break;
            }
        }
    }

    // Selection Sort: O(n^2) comparisons, at most O(n) swaps.
    static void selectionSort(DynamicArray<Item>& items, SortField field, bool ascending,
                              int& comparisonsOut, int& swapsOut) {
        comparisonsOut = 0;
        swapsOut = 0;
        const int n = items.size();
        for (int i = 0; i < n - 1; ++i) {
            int bestIdx = i;
            for (int j = i + 1; j < n; ++j) {
                ++comparisonsOut;
                if (shouldSwap(items[bestIdx], items[j], field, ascending)) {
                    bestIdx = j;
                }
            }
            if (bestIdx != i) {
                swapItems(items[i], items[bestIdx]);
                ++swapsOut;
            }
        }
    }
};

} // namespace campus::dsa
