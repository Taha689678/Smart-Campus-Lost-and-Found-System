#include "dsa/AVLTree.h"
#include "dsa/BST.h"
#include "dsa/DynamicArray.h"
#include "dsa/LinkedList.h"
#include "dsa/Queue.h"
#include "dsa/Searching.h"
#include "dsa/Sorting.h"
#include "dsa/Stack.h"
#include "services/CampusService.h"
#include "services/SmartMatcher.h"
#include "storage/CsvStorage.h"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;
using namespace campus;

static int gTestsPassed = 0;

#define CHECK(cond, msg)                                                      \
    do {                                                                      \
        if (!(cond)) {                                                        \
            std::cerr << "[FAIL] " << (msg) << " (" << __FILE__ << ":"        \
                      << __LINE__ << ")\n";                                   \
            return 1;                                                         \
        }                                                                     \
    } while (0)

#define PASS(name)                                                            \
    do {                                                                      \
        ++gTestsPassed;                                                       \
        std::cout << "[PASS] " << (name) << "\n";                             \
    } while (0)

int main() {
    std::cout << "=== Smart Campus Lost & Found — DSA & Service Test Suite ===\n";

    // 1. Dynamic Array: pushBack, auto-resize, insertAt, removeAt, manual resize
    {
        dsa::DynamicArray<int> arr(2);
        CHECK(arr.capacity() == 2 && arr.isEmpty(), "Initial capacity should be 2");
        arr.pushBack(10);
        arr.pushBack(30);
        arr.pushBack(40); // triggers resize 2 -> 4
        CHECK(arr.size() == 3 && arr.capacity() == 4 && arr.resizeCount() == 1,
              "DynamicArray should resize from 2 to 4");
        arr.insertAt(1, 20);
        CHECK(arr[0] == 10 && arr[1] == 20 && arr[2] == 30 && arr[3] == 40,
              "insertAt should shift elements cleanly");
        arr.removeAt(2);
        CHECK(arr.size() == 3 && arr[2] == 40, "removeAt should shift elements left");
        bool threw = false;
        try {
            arr.get(99);
        } catch (const std::out_of_range&) {
            threw = true;
        }
        CHECK(threw, "Out-of-bounds access must throw");
        PASS("T1: DynamicArray insertion, deletion, resizing, bounds check");
    }

    // 2. Singly Linked List: insertAtBeginning, insertAtEnd, searchById, updateById, deleteById
    {
        dsa::SinglyLinkedList<Item> list;
        Item a{"ITM-1", "Phone", "Electronics", "", "Lib", "2026-12-01", "Lost", "Active", "A", "a@c.edu", false};
        Item b{"ITM-2", "Keys", "Keys & Access", "", "Gate", "2026-12-02", "Found", "Active", "B", "b@c.edu", false};
        Item c{"ITM-3", "Book", "Books & Stationery", "", "Lab", "2026-12-03", "Lost", "Active", "C", "c@c.edu", false};
        list.insertAtEnd(b);
        list.insertAtBeginning(a);
        list.insertAtEnd(c);
        CHECK(list.count() == 3, "LinkedList count should be 3");
        dsa::DynamicArray<Item> snap = list.toArray();
        CHECK(snap[0].id == "ITM-1" && snap[1].id == "ITM-2" && snap[2].id == "ITM-3",
              "Head/Tail order must be preserved");
        Item updatedB = b;
        updatedB.name = "Brass Keys";
        CHECK(list.updateById("ITM-2", updatedB), "updateById should succeed");
        CHECK(list.searchById("ITM-2")->name == "Brass Keys", "searchById should reflect updated name");
        CHECK(list.deleteById("ITM-1") && list.deleteById("ITM-3") && list.count() == 1,
              "deleteById should remove head and tail accurately");
        CHECK(!list.deleteById("MISSING"), "deleteById on missing ID must return false");
        PASS("T2: SinglyLinkedList head/tail insert, search, update, delete, traversal");
    }

    // 3. Stack (LIFO): push, pop, peek, underflow guard
    {
        dsa::CustomStack<std::string> st;
        st.push("First");
        st.push("Second");
        CHECK(st.peek() == "Second" && st.size() == 2, "Peek must return top");
        CHECK(st.pop() == "Second", "Pop must return LIFO top");
        CHECK(st.pop() == "First" && st.isEmpty(), "Stack should now be empty");
        bool threw = false;
        try {
            st.pop();
        } catch (const std::runtime_error&) {
            threw = true;
        }
        CHECK(threw, "Empty stack pop must throw");
        PASS("T3: CustomStack LIFO push, pop, peek, underflow safety");
    }

    // 4. Queue (FIFO): enqueue, dequeue, front, underflow guard
    {
        dsa::CustomQueue<std::string> q;
        q.enqueue("CLM-1");
        q.enqueue("CLM-2");
        q.enqueue("CLM-3");
        CHECK(q.front() == "CLM-1" && q.size() == 3, "Front must be CLM-1");
        CHECK(q.dequeue() == "CLM-1", "First dequeue must be CLM-1");
        CHECK(q.dequeue() == "CLM-2", "Second dequeue must be CLM-2");
        CHECK(q.dequeue() == "CLM-3" && q.isEmpty(), "Third dequeue must be CLM-3");
        bool threw = false;
        try {
            q.dequeue();
        } catch (const std::runtime_error&) {
            threw = true;
        }
        CHECK(threw, "Empty queue dequeue must throw");
        PASS("T4: CustomQueue FIFO enqueue, dequeue, front, underflow safety");
    }

    // 5. BST: insert, search, traversals, min/max, all 3 deletion cases
    {
        dsa::BinarySearchTree bst;
        for (const char* k : {"50", "30", "70", "20", "40", "60", "80"}) {
            bst.insert(k);
        }
        CHECK(bst.size() == 7 && bst.findMin() == "20" && bst.findMax() == "80",
              "BST min/max/size check failed");
        int comps = 0;
        CHECK(bst.search("60", &comps) && comps >= 2, "BST search should find 60");
        CHECK(bst.remove("20") == "Leaf", "Deleting 20 must be Leaf case");
        CHECK(bst.remove("30") == "OneChild", "Deleting 30 (only child 40) must be OneChild case");
        CHECK(bst.remove("70") == "TwoChildren", "Deleting 70 (children 60,80) must be TwoChildren case");
        dsa::DynamicArray<std::string> in = bst.inorder();
        CHECK(in.size() == 4 && in[0] == "40" && in[1] == "50" && in[2] == "60" && in[3] == "80",
              "BST inorder after 3 deletions must remain sorted");
        CHECK(!bst.preorder().isEmpty() && !bst.postorder().isEmpty(), "Traversals must populate");
        PASS("T5: BST insert, search, min/max, traversals, Leaf/OneChild/TwoChildren delete");
    }

    // 6. AVL Tree: LL, RR, LR, RL rotations and deletion rebalancing
    {
        dsa::AVLTree avl;
        // LL -> Right Rotate
        avl.insert("30"); avl.insert("20"); avl.insert("10");
        CHECK(avl.lastRotation().find("LL") != std::string::npos && avl.height() == 2,
              "AVL LL rotation must keep height 2");

        // RR -> Left Rotate
        avl.clear();
        avl.insert("10"); avl.insert("20"); avl.insert("30");
        CHECK(avl.lastRotation().find("RR") != std::string::npos && avl.height() == 2,
              "AVL RR rotation must keep height 2");

        // LR -> Left then Right
        avl.clear();
        avl.insert("30"); avl.insert("10"); avl.insert("20");
        CHECK(avl.lastRotation().find("LR") != std::string::npos && avl.height() == 2,
              "AVL LR rotation must keep height 2");

        // RL -> Right then Left
        avl.clear();
        avl.insert("10"); avl.insert("30"); avl.insert("20");
        CHECK(avl.lastRotation().find("RL") != std::string::npos && avl.height() == 2,
              "AVL RL rotation must keep height 2");

        avl.insert("25"); avl.insert("35");
        CHECK(avl.remove("10") && avl.search("25"), "AVL delete and search must stay valid");
        PASS("T6: AVL LL, RR, LR, RL rotations and delete rebalancing");
    }

    // 7. Searching & Sorting: Linear Search, BST Search, Bubble Sort, Selection Sort
    {
        dsa::SinglyLinkedList<Item> repo;
        dsa::BinarySearchTree bst;
        Item i1{"ITM-3", "Zebra Case", "Bags & Accessories", "", "Lib", "2026-12-09", "Lost", "Active", "A", "a", false};
        Item i2{"ITM-1", "Apple Pencil", "Electronics", "", "Lab", "2026-12-05", "Found", "Active", "B", "b", false};
        Item i3{"ITM-2", "Blue Notebook", "Books & Stationery", "", "Hall", "2026-12-07", "Lost", "Active", "C", "c", false};
        repo.insertAtEnd(i1); repo.insertAtEnd(i2); repo.insertAtEnd(i3);
        bst.insert(i1.id, i1.name); bst.insert(i2.id, i2.name); bst.insert(i3.id, i3.name);

        dsa::DynamicArray<Item> arr1 = repo.toArray();
        int linComp = 0, bstComp = 0;
        CHECK(dsa::Searching::linearSearchById(arr1, "ITM-2", linComp) == 2 && linComp == 3,
              "Linear search should take 3 comparisons for 3rd element");
        Item bstOut;
        CHECK(dsa::Searching::bstSearchById(bst, repo, "ITM-2", bstComp, bstOut) && bstOut.name == "Blue Notebook",
              "BST search should locate ITM-2");

        int bComp = 0, bSwap = 0;
        dsa::Sorting::bubbleSort(arr1, dsa::SortField::ByName, true, bComp, bSwap);
        CHECK(arr1[0].name == "Apple Pencil" && arr1[2].name == "Zebra Case",
              "Bubble sort ascending by name failed");

        dsa::DynamicArray<Item> arr2 = repo.toArray();
        int sComp = 0, sSwap = 0;
        dsa::Sorting::selectionSort(arr2, dsa::SortField::ByDate, false, sComp, sSwap);
        CHECK(arr2[0].reportDate == "2026-12-09" && arr2[2].reportDate == "2026-12-05",
              "Selection sort descending by date failed");
        PASS("T7: Linear search, BST search, Bubble sort, Selection sort");
    }

    // 8. End-to-End CampusService, Undo Stack, FIFO Claims, Smart Matching & CSV Persistence
    {
        const fs::path tempDir = fs::temp_directory_path() / "smart_campus_test_data";
        std::error_code ec;
        fs::remove_all(tempDir, ec);

        services::CampusService svc(tempDir.string());
        CHECK(svc.initialize(true).success, "Initial seed & load should succeed");
        CHECK(svc.itemList().count() == 8, "Sample seed should have 8 items");

        // Duplicate ID rejection
        Item dup{"ITM-1004", "Dup", "Electronics", "desc", "Lab", "2026-12-10", "Lost", "Active", "Test", "t@c.edu", false};
        CHECK(!svc.addItem(dup, "Student").success, "Duplicate ID must fail");

        // Add item with commas & quotes in description to verify RFC-4180 CSV escaping
        Item added{"ITM-9001", "Dell XPS, \"Silver\" Edition", "Electronics",
                   "Sticker on lid, charger, and grey sleeve", "Engineering Block Lab 204",
                   "2026-12-07", "Lost", "Active", "Taha", "taha@campus.edu", false};
        CHECK(svc.addItem(added, "Student").success, "Valid user item should add cleanly");
        CHECK(svc.bstIndex().search("ITM-9001") && svc.avlIndex().search("ITM-9001"),
              "BST & AVL must stay synchronized on addItem");

        // Rule-Based Smart Matching against sample ITM-1007 (Silver Laptop in Grey Sleeve)
        auto matches = svc.findSmartMatches(added, 15);
        CHECK(!matches.isEmpty() && matches[0].candidateItem.id == "ITM-1007" && matches[0].score >= 50,
              "SmartMatcher should strongly match ITM-9001 with ITM-1007");

        // Update + Undo Update
        Item updated = added;
        updated.location = "Central Library";
        CHECK(svc.updateItem(updated, "Admin").success, "updateItem should succeed");
        CHECK(svc.findItemById("ITM-9001")->location == "Central Library", "Updated location expected");
        CHECK(svc.undoLastAction().success, "Undo update should succeed");
        CHECK(svc.findItemById("ITM-9001")->location == "Engineering Block Lab 204",
              "Undo update must restore previous location");

        // Delete + Undo Delete
        CHECK(svc.deleteItem("ITM-9001", "Admin").success, "deleteItem should succeed");
        CHECK(svc.findItemById("ITM-9001") == nullptr && !svc.bstIndex().search("ITM-9001"),
              "Deleted item must disappear from LinkedList and BST");
        CHECK(svc.undoLastAction().success, "Undo delete should restore item");
        CHECK(svc.findItemById("ITM-9001") != nullptr && svc.bstIndex().search("ITM-9001"),
              "Undo delete must restore item in LinkedList and BST");

        // FIFO Claim workflow
        Claim c{"CLM-9001", "ITM-1007", "Taha", "SE-067", "taha@c.edu", "Robotics sticker & grey sleeve",
                "2026-12-10", "Pending", "", false};
        CHECK(svc.submitClaim(c).success, "Claim submission on Found Active item should succeed");
        // Top of stack is now non-undoable SubmitClaim -> undo must refuse honestly
        CHECK(!svc.undoLastAction().success, "Non-undoable SubmitClaim must not falsely succeed");

        // Sample queue already had CLM-2003, CLM-2004 ahead of CLM-9001 (strict FIFO!)
        Claim front;
        CHECK(svc.peekNextPendingClaim(front) && front.claimId == "CLM-2003",
              "First queued pending claim must be CLM-2003");
        CHECK(svc.processNextClaim(true, "Verified", "Admin").success, "Process CLM-2003");
        CHECK(svc.markClaimItemReturned("CLM-2003", "Admin").success, "Mark CLM-2003 Returned");
        CHECK(svc.findItemById("ITM-1002")->status == "Returned", "Item status must become Returned");

        // Reload from disk in fresh CampusService instance and verify CSV persistence (including commas & quotes!)
        services::CampusService reloaded(tempDir.string());
        CHECK(reloaded.initialize(false).success, "Reload from CSV should succeed");
        const Item* persisted = reloaded.findItemById("ITM-9001");
        CHECK(persisted != nullptr && persisted->name == "Dell XPS, \"Silver\" Edition",
              "Persisted item with commas and quotes must reload identically");
        CHECK(reloaded.findItemById("ITM-1002")->status == "Returned",
              "Updated item status must persist across restarts");

        // Append malformed line to items.csv and confirm safe skip without losing valid rows
        {
            std::ofstream bad(tempDir / "items.csv", std::ios::app);
            bad << "broken,malformed,row\n";
        }
        services::CampusService tolerant(tempDir.string());
        CHECK(tolerant.initialize(false).success && tolerant.findItemById("ITM-9001") != nullptr,
              "Malformed CSV row must be skipped safely without losing valid records");

        fs::remove_all(tempDir, ec);
        PASS("T8: CampusService CRUD, Undo, FIFO Claims, Smart Matching, CSV persistence & malformed row recovery");
    }

    std::cout << "\nAll " << gTestsPassed << " test suites PASSED.\n";
    return 0;
}
