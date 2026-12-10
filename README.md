# Smart Campus Lost & Found System (C++17 + Qt 6 Widgets + Custom DSA)

A complete, native Windows desktop application built with **C++17**, **Qt 6 Widgets**, **Qt Style Sheets (QSS)**, and **CMake** for a university Data Structures and Algorithms (DSA) project.

Every core data structure and algorithm is implemented manually from scratch in clean, readable C++17 — **without** replacing required structures with `std::vector`, `std::list`, `std::stack`, `std::queue`, `std::map`, or `std::unordered_map`.

---

## 1. Project Objectives & Workflows

The system helps university students report and recover lost or found belongings while allowing campus administrators to manage inventory and review ownership claims fairly.

### Student Workflow
- **Welcome / Role Selection:** Sign in with demo credentials or 1-click role login.
- **Dashboard:** View live calculated totals (Lost, Found, Pending Claims, Returned) and recent activity.
- **Report Lost / Found Items:** Submit validated item reports (choosing insertion at beginning or end of the Singly Linked List) and immediately inspect **Rule-Based Smart Matching** suggestions.
- **Browse, Search, Filter & Sort:** Filter by category, status, or origin (`Sample` vs `User`), search with Linear Search or BST Search, and sort using Bubble Sort or Selection Sort.
- **Submit & Track Claims:** Submit ownership proof for active Found items (enqueued into the FIFO Queue) and track live queue position and administrator notes.

### Administrator Workflow
- **Item Management:** Add, update, and delete items with validation, confirmation dialogs, and automatic synchronization across the Singly Linked List, BST, AVL Tree, and CSV files.
- **FIFO Claim Processing:** Peek the front pending claim, approve or reject in strict First-In, First-Out order, and mark approved items as **Returned**.
- **Activity Stack & Undo:** Inspect LIFO activity history and undo supported item mutations (`AddItem`, `UpdateItem`, `DeleteItem`).

### Demo Login Credentials
| Role | Username | Password | Quick Access |
|---|---|---|---|
| **Student** | `student` | `campus123` | `Quick Enter: Student Demo` button |
| **Admin** | `admin` | `admin123` | `Quick Enter: Admin Demo` button |

---

## 2. Technologies Used

- **Language:** C++17
- **GUI Framework:** Qt 6 Widgets + Qt 6 SVG + QSS (`resources/theme.qss`)
- **Build System:** CMake 3.21+ (with MSVC 2022 / Ninja)
- **Persistence:** Local RFC-4180 CSV storage (`data/items.csv`, `data/claims.csv`, `data/activity.csv`)

---

## 3. Windows Setup Instructions (Qt 6 + CMake + MSVC)

### Option A: Official Qt Online Installer
1. Install **Visual Studio 2022** (with *Desktop development with C++* workload) and **CMake**.
2. Download the Qt Online Installer from [qt.io/download-qt-installer](https://www.qt.io/download-qt-installer) and install **Qt 6.8.x** (`MSVC 2022 64-bit`).

### Option B: Fast CLI Install via `aqtinstall` (Used in This Workspace)
```powershell
pip install aqtinstall
aqt install-qt windows desktop 6.8.3 win64_msvc2022_64 -O D:\Qt --archives qtbase qtsvg qttools d3dcompiler_47 opengl32sw
```

---

## 4. Build & Run Commands (Windows PowerShell)

Initialize the MSVC x64 environment, configure with CMake, build both the GUI application and the automated test executable, and run:

```powershell
# 1. Open "x64 Native Tools Command Prompt for VS 2022" (or call vcvars64.bat)
call "C:\Program Files\Microsoft Visual Studio\2022\Preview\VC\Auxiliary\Build\vcvars64.bat"

# 2. Configure with CMake (pointing CMAKE_PREFIX_PATH to your Qt 6 installation)
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="D:\Qt\6.8.3\msvc2022_64"

# 3. Build GUI app + Automated DSA Test Suite
cmake --build build

# 4. Deploy Qt runtime DLLs (first time only)
D:\Qt\6.8.3\msvc2022_64\bin\windeployqt.exe build\SmartCampusLostAndFound.exe

# 5. Run the Automated DSA & Service Test Suite
.\build\SmartCampusTests.exe

# 6. Launch the Desktop Application
.\build\SmartCampusLostAndFound.exe
```

---

## 5. Project Folder Structure

```text
Smart Campus Found and Lost System/
├── CMakeLists.txt
├── README.md
├── data/
│   ├── items.csv                  # Pre-loaded campus sample items (marked isSample=1)
│   ├── claims.csv                 # Sample claims (Pending, Approved, Returned)
│   └── activity.csv               # Initial sample activity log
├── resources/
│   ├── resources.qrc
│   └── theme.qss                  # Deep Navy + Indigo/Cyan modern QSS theme
├── screenshots/                   # Rendered screenshots of the running Qt 6 GUI
├── src/
│   ├── main.cpp
│   ├── models/
│   │   ├── Item.h
│   │   ├── Claim.h
│   │   ├── ActionRecord.h
│   │   └── MatchResult.h
│   ├── dsa/
│   │   ├── DynamicArray.h         # Manual heap-backed dynamic array
│   │   ├── LinkedList.h           # Authoritative Singly Linked List repository
│   │   ├── Stack.h                # Custom LIFO Stack for activity & undo
│   │   ├── Queue.h                # Custom FIFO Queue for pending claims
│   │   ├── TreeVisualNode.h       # Visual node metadata for tree rendering
│   │   ├── BST.h                  # Custom Binary Search Tree (Item ID index)
│   │   ├── AVLTree.h              # Self-balancing AVL Tree (LL, RR, LR, RL)
│   │   ├── Searching.h            # Linear Search & BST Search
│   │   └── Sorting.h              # Bubble Sort & Selection Sort
│   ├── storage/
│   │   ├── CsvStorage.h
│   │   └── CsvStorage.cpp         # RFC-4180 CSV parser/writer with escaping
│   ├── services/
│   │   ├── SmartMatcher.h
│   │   ├── SmartMatcher.cpp       # Rule-Based Smart Matching engine
│   │   ├── CampusService.h
│   │   └── CampusService.cpp      # Coordinates DSA structures & validation
│   └── ui/
│       ├── IconHelper.h           # In-memory crisp SVG vector icons
│       ├── TreeVisualizerWidget.h/.cpp  # QPainter live BST & AVL diagram
│       ├── Dialogs.h/.cpp         # Add/Edit Item & Claim Decision dialogs
│       ├── DsaLabWidget.h/.cpp    # 7-tab Interactive DSA Lab
│       └── MainWindow.h/.cpp      # 15-screen responsive Qt 6 interface
└── tests/
    └── TestSuite.cpp              # Automated unit & integration tests
```

---

## 6. DSA Mapping Table & Explanation

| DSA Concept | Implementation | Actual Application Use |
|---|---|---|
| **Array** | `dsa::DynamicArray<T>` | Manual heap buffer with capacity doubling, `insertAt`, `removeAt`, table snapshots, sorting, and DSA Lab |
| **Linked List** | `dsa::SinglyLinkedList<Item>` | **Primary authoritative repository** for all Lost & Found item records (`insertAtBeginning`, `insertAtEnd`, `searchById`, `updateById`, `deleteById`, `count`) |
| **Stack** | `dsa::CustomStack<ActionRecord>` | LIFO activity history and **Undo** reversal for `AddItem`, `UpdateItem`, and `DeleteItem` |
| **Queue** | `dsa::CustomQueue<Claim>` | Strict **FIFO Queue** for reviewing pending ownership claims in submission order |
| **BST** | `dsa::BinarySearchTree` | Synchronized secondary **Item ID index** supporting $O(h)$ lookup, Min/Max, Inorder/Preorder/Postorder traversals, and Leaf / One-Child / Two-Children deletion |
| **AVL Tree** | `dsa::AVLTree` | Synchronized balanced Item ID index & DSA Lab demonstration supporting height, balance factor, and **LL, RR, LR, RL rotations** |
| **Searching** | `dsa::Searching` | Linear Search ($O(n)$) for multi-field queries and ID scan vs. BST Search ($O(h)$) for exact Item ID lookup |
| **Sorting** | `dsa::Sorting` | Manual **Bubble Sort** (with early-exit optimization) and **Selection Sort** across ID, Name, Date, Category, and Status |
| **Recursion** | Recursive tree operations | Recursive insertion, search, deletion, height calculation, and traversals in BST and AVL Tree |

### Why Each Structure Was Selected
1. **Singly Linked List (`items_`)**: Ideal for dynamic campus reports where items are continuously added (at head for newest-first or tail for chronological order) and deleted without shifting contiguous memory.
2. **Dynamic Array (`DynamicArray<T>`)**: Provides $O(1)$ random access needed for sorting algorithms (`BubbleSort`, `SelectionSort`), table rendering, and matching loops.
3. **Stack (LIFO)**: Naturally models Undo (`Ctrl+Z`-style behavior) because the most recent action sits on top (`peek()`/`pop()`) with full `beforeItem`/`afterItem` snapshots.
4. **Queue (FIFO)**: Guarantees fairness — the student who submits a claim first is guaranteed to be reviewed first (`enqueue()` at rear, `dequeue()` at front).
5. **BST & AVL Tree**: Speed up exact Item ID lookups compared to scanning the Linked List linearly, and allow side-by-side comparison of unbalanced vs. self-balanced heights.

---

## 7. Time & Space Complexity Summary

| Operation / Algorithm | Best Case | Average Case | Worst Case | Space |
|---|---|---|---|---|
| **DynamicArray** `pushBack` | $O(1)$ | $O(1)$ amortized | $O(n)$ (on resize) | $O(n)$ |
| **DynamicArray** `insertAt` / `removeAt` | $O(1)$ (end) | $O(n)$ | $O(n)$ | $O(1)$ aux |
| **SinglyLinkedList** `insertAtBeginning` | $O(1)$ | $O(1)$ | $O(1)$ | $O(n)$ |
| **SinglyLinkedList** `insertAtEnd` / `searchById` / `deleteById` | $O(1)$ (head) | $O(n)$ | $O(n)$ | $O(1)$ aux |
| **CustomStack** `push` / `pop` / `peek` | $O(1)$ | $O(1)$ | $O(1)$ | $O(n)$ |
| **CustomQueue** `enqueue` / `dequeue` / `front` | $O(1)$ | $O(1)$ | $O(1)$ | $O(n)$ |
| **BST** `search` / `insert` / `delete` | $O(1)$ | $O(\log n)$ | $O(n)$ (skewed) | $O(h)$ stack |
| **AVL Tree** `search` / `insert` / `delete` | $O(1)$ | $O(\log n)$ | $O(\log n)$ | $O(\log n)$ |
| **Linear Search** | $O(1)$ | $O(n)$ | $O(n)$ | $O(1)$ |
| **Bubble Sort** (with early-exit) | $O(n)$ | $O(n^2)$ | $O(n^2)$ | $O(1)$ |
| **Selection Sort** | $O(n^2)$ | $O(n^2)$ | $O(n^2)$ | $O(1)$ |

### BST vs. AVL Comparison
- **Binary Search Tree (BST):** Simpler implementation without rotations, but inserting already-sorted Item IDs (e.g., `ITM-1001`, `ITM-1002`, `ITM-1003`, ...) produces a right-skewed chain of height $n$, degrading search to $O(n)$.
- **AVL Tree:** Enforces $|height(left) - height(right)| \le 1$ at every node using LL, RR, LR, and RL rotations, guaranteeing $O(\log n)$ height even when IDs arrive sequentially.

---

## 8. Rule-Based Smart Matching (Deterministic, Non-AI)

When a student reports a Lost (or Found) item, `SmartMatcher` compares it against active opposite-type records using transparent scoring rules (0–100 points):
- **Item Name Similarity (up to 35 pts):** Exact match (+35), phrase containment (+25), or shared meaningful tokens.
- **Category Match (25 pts):** Exact category match.
- **Description Keywords (up to 20 pts):** Overlapping non-stopword keywords across descriptions.
- **Campus Location (up to 12 pts):** Exact building/room match (+12) or shared campus zone word (+8).
- **Report Date Proximity (up to 8 pts):** Within 0–2 days (+8), 3–7 days (+5), or 8–14 days (+2).

Every candidate displays its exact score and itemized reasons.

---

## 9. Test Cases & Verification Results

Automated C++17 verification is implemented in `tests/TestSuite.cpp`:
- **T1 (DynamicArray):** Push back, automatic capacity doubling (`2 -> 4`), `insertAt` shifting, `removeAt` shifting, out-of-bounds exception.
- **T2 (SinglyLinkedList):** `insertAtBeginning`, `insertAtEnd`, `searchById`, `updateById`, `deleteById` (head/tail/missing), `toArray`, `count`.
- **T3 (CustomStack):** LIFO `push`, `pop`, `peek`, empty-stack underflow guard.
- **T4 (CustomQueue):** FIFO `enqueue`, `dequeue`, `front`, empty-queue underflow guard.
- **T5 (BST):** `insert`, `search` comparison count, `findMin`, `findMax`, traversals, and all 3 deletion cases (**Leaf**, **OneChild**, **TwoChildren**).
- **T6 (AVL Tree):** **LL**, **RR**, **LR**, and **RL** rotations plus post-delete rebalancing.
- **T7 (Searching & Sorting):** Linear Search vs. BST Search comparisons, Bubble Sort ascending by Name, Selection Sort descending by Date.
- **T8 (End-to-End Service & CSV):** Duplicate ID rejection, RFC-4180 CSV escaping (commas & quotes), Rule-Based Smart Matching (`ITM-9001` vs `ITM-1007`), Undo Update, Undo Delete, honest refusal of non-undoable claim audit entries, FIFO claim dequeue + return handover, persistence across restart, and safe skipping of malformed CSV lines.

*(Verified by running `.\build\SmartCampusTests.exe` — **All 8 test suites PASSED** (`T1`–`T8`) and `.\build\SmartCampusLostAndFound.exe` launched with exit code `0`.)*

### Screenshots
Captured directly from the running Qt 6 application under `screenshots/`:
- `screenshots/01_login.png` — Welcome / Role Selection & Demo Credentials
- `screenshots/02_dashboard.png` — Main Campus Dashboard with live KPI cards & FIFO preview
- `screenshots/03_lost_items.png` — Lost Items browse, search, filter & Bubble/Selection sort
- `screenshots/04_smart_matches.png` — Linear vs BST Search & Rule-Based Smart Matching
- `screenshots/05_admin_fifo_claims.png` — Admin FIFO Claim Queue & Return Handover
- `screenshots/06_dsa_lab_avl.png` — Interactive DSA Lab: Live AVL Tree with height & balance factors
- `screenshots/07_dsa_lab_bst.png` — Interactive DSA Lab: Live Binary Search Tree & 3 delete cases

---

## 10. Limitations & Future Improvements

- **Limitations:** Single-desktop local CSV storage (not multi-user networked), fixed demo credentials rather than hashed university SSO, and basic $O(n^2)$ educational sorting algorithms.
- **Future Improvements:** Hash Table ($O(1)$ average ID lookup), Min-Heap / Priority Queue for urgent high-value items (e.g., passports/laptops), SQLite/PostgreSQL backend, and image attachment previews.

---

## 11. University Viva Questions & Answers

1. **Q: Why did you store primary item records in a Singly Linked List while also maintaining a BST and AVL Tree?**
   - **A:** The Singly Linked List is our single authoritative repository supporting dynamic head/tail insertion and deletion without shifting arrays. The BST and AVL Tree act as synchronized secondary Item ID indexes so exact ID searches run faster without duplicating full item records inconsistently.
2. **Q: What happens if you insert sequential IDs like `ITM-1001`, `ITM-1002`, `ITM-1003` into a standard BST vs. an AVL Tree?**
   - **A:** A standard BST becomes right-skewed (height $n$, $O(n)$ search), whereas the AVL Tree triggers RR (left) rotations whenever balance factor drops to `-2`, keeping height $O(\log n)$.
3. **Q: How does your Undo feature work, and why can't every action be undone?**
   - **A:** `AddItem`, `UpdateItem`, and `DeleteItem` push an `ActionRecord` onto our LIFO Stack containing full `beforeItem` / `afterItem` snapshots so the mutation can be reversed cleanly across the Linked List, BST, AVL Tree, and CSV files. Claim workflow transitions are marked audit-only (`undoable = false`) so the stack never makes false undo claims.
4. **Q: How does the Queue enforce fairness for claims?**
   - **A:** Pending claims are added at the rear (`enqueue`) and admins can only review/dequeue from the front (`front()` / `dequeue()`), guaranteeing First-In, First-Out processing.
5. **Q: How does Bubble Sort differ from Selection Sort in your project?**
   - **A:** Both are $O(n^2)$ worst-case, but our Bubble Sort includes an early-exit flag giving $O(n)$ on already-sorted lists (with more swaps on unsorted data), while Selection Sort always scans for the minimum/maximum in $O(n^2)$ comparisons and performs at most $n-1$ swaps.
6. **Q: How do you handle commas and quotes inside item descriptions in CSV files?**
   - **A:** `CsvStorage` implements RFC-4180 quoting: any field containing commas, quotes, or newlines is wrapped in double quotes with internal quotes doubled (`""`), and parsed statefully character-by-character.
