#include "DsaLabWidget.h"
#include "../dsa/Searching.h"
#include "../dsa/Sorting.h"

#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

namespace campus::ui {

namespace {

QString joinArray(const dsa::DynamicArray<std::string>& arr, const QString& sep = " -> ") {
    if (arr.isEmpty()) {
        return "(empty)";
    }
    QString out;
    for (int i = 0; i < arr.size(); ++i) {
        if (i > 0) out += sep;
        out += QString::fromStdString(arr[i]);
    }
    return out;
}

} // namespace

DsaLabWidget::DsaLabWidget(services::CampusService* service, QWidget* parent)
    : QWidget(parent), service_(service), arraySandbox_(4) {
    // Seed sandbox array with 3 initial campus tags so capacity=4 vs size=3 is visible immediately
    arraySandbox_.pushBack("ITM-1001 (Calculator)");
    arraySandbox_.pushBack("ITM-1002 (Student ID)");
    arraySandbox_.pushBack("ITM-1003 (Hostel Keys)");

    // Seed sandbox linked list
    Item s1{"ITM-201", "Blue Water Bottle", "Other", "", "Library", "2026-12-08", "Found", "Active", "Ali", "ali@campus.edu", true};
    Item s2{"ITM-202", "USB Flash Drive 64GB", "Electronics", "", "CS Lab 1", "2026-12-09", "Lost", "Active", "Sara", "sara@campus.edu", true};
    listSandbox_.insertAtEnd(s1);
    listSandbox_.insertAtEnd(s2);

    // Seed sandbox stack & queue
    stackSandbox_.push("Action #1: Reported Lost Bottle");
    stackSandbox_.push("Action #2: Updated Location -> Lab 2");
    queueSandbox_.enqueue("CLM-301 | Student: Ayesha (First In)");
    queueSandbox_.enqueue("CLM-302 | Student: Bilal (Second In)");

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(12);

    auto* banner = new QLabel(
        "Interactive DSA Lab — Experiment directly with the custom C++17 data structures powering this application. "
        "Zero STL containers (vector/list/stack/queue/map) are used in the DSA layer.",
        this);
    banner->setObjectName("CardMuted");
    banner->setWordWrap(true);
    root->addWidget(banner);

    tabs_ = new QTabWidget(this);
    tabs_->addTab(buildDynamicArrayTab(), "1. Dynamic Array");
    tabs_->addTab(buildLinkedListTab(), "2. Singly Linked List");
    tabs_->addTab(buildStackTab(), "3. Stack (LIFO)");
    tabs_->addTab(buildQueueTab(), "4. Queue (FIFO)");
    tabs_->addTab(buildBstTab(), "5. Binary Search Tree");
    tabs_->addTab(buildAvlTab(), "6. AVL Tree (Rotations)");
    tabs_->addTab(buildSearchSortTab(), "7. Search && Sort");

    root->addWidget(tabs_, 1);
    refreshFromService();
}

QWidget* DsaLabWidget::buildDynamicArrayTab() {
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setSpacing(12);

    auto* controls = new QGroupBox("Manual Heap-Allocated DynamicArray<std::string> Controls", page);
    auto* row = new QHBoxLayout(controls);

    arrValueEdit_ = new QLineEdit(page);
    arrValueEdit_->setPlaceholderText("Element value (e.g., ITM-1009 Laptop)");
    arrIndexSpin_ = new QSpinBox(page);
    arrIndexSpin_->setRange(0, 100);
    arrIndexSpin_->setPrefix("Index: ");
    arrResizeSpin_ = new QSpinBox(page);
    arrResizeSpin_->setRange(1, 64);
    arrResizeSpin_->setValue(8);
    arrResizeSpin_->setPrefix("Cap: ");

    auto* pushBtn = new QPushButton("Push Back", page);
    pushBtn->setProperty("variant", "primary");
    auto* insertBtn = new QPushButton("Insert At", page);
    insertBtn->setProperty("variant", "accent");
    auto* removeBtn = new QPushButton("Remove At", page);
    removeBtn->setProperty("variant", "danger");
    auto* resizeBtn = new QPushButton("Manual Resize", page);
    auto* clearBtn = new QPushButton("Clear", page);

    row->addWidget(arrValueEdit_, 2);
    row->addWidget(arrIndexSpin_);
    row->addWidget(pushBtn);
    row->addWidget(insertBtn);
    row->addWidget(removeBtn);
    row->addWidget(arrResizeSpin_);
    row->addWidget(resizeBtn);
    row->addWidget(clearBtn);
    layout->addWidget(controls);

    arrStatsLabel_ = new QLabel(page);
    arrStatsLabel_->setObjectName("CardTitle");
    layout->addWidget(arrStatsLabel_);

    arrLogLabel_ = new QLabel("Ready. Try pushing 2+ items to trigger automatic capacity doubling (4 -> 8).", page);
    arrLogLabel_->setObjectName("CardMuted");
    layout->addWidget(arrLogLabel_);

    arrTable_ = new QTableWidget(page);
    arrTable_->setColumnCount(3);
    arrTable_->setHorizontalHeaderLabels({"Slot Index", "State", "Stored Element"});
    arrTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    arrTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    arrTable_->setAlternatingRowColors(true);
    layout->addWidget(arrTable_, 1);

    connect(pushBtn, &QPushButton::clicked, this, [this]() {
        const std::string val = arrValueEdit_->text().trimmed().toStdString();
        if (val.empty()) {
            emit notifyUser("Enter a value before pushing to DynamicArray.", true);
            return;
        }
        const int beforeCap = arraySandbox_.capacity();
        arraySandbox_.pushBack(val);
        arrValueEdit_->clear();
        QString msg = QString("pushBack('%1') succeeded.").arg(QString::fromStdString(val));
        if (arraySandbox_.capacity() != beforeCap) {
            msg += QString(" Array was full -> automatically resized capacity %1 -> %2!")
                       .arg(beforeCap).arg(arraySandbox_.capacity());
        }
        arrLogLabel_->setText(msg);
        refreshArrayView();
    });

    connect(insertBtn, &QPushButton::clicked, this, [this]() {
        const std::string val = arrValueEdit_->text().trimmed().toStdString();
        const int idx = arrIndexSpin_->value();
        if (val.empty()) {
            emit notifyUser("Enter a value to insert.", true);
            return;
        }
        if (idx < 0 || idx > arraySandbox_.size()) {
            emit notifyUser(QString("Index %1 out of range [0..%2].").arg(idx).arg(arraySandbox_.size()), true);
            return;
        }
        arraySandbox_.insertAt(idx, val);
        arrValueEdit_->clear();
        arrLogLabel_->setText(QString("insertAt(%1, '%2') shifted right elements and inserted.").arg(idx).arg(QString::fromStdString(val)));
        refreshArrayView();
    });

    connect(removeBtn, &QPushButton::clicked, this, [this]() {
        const int idx = arrIndexSpin_->value();
        if (idx < 0 || idx >= arraySandbox_.size()) {
            emit notifyUser(QString("Cannot remove: index %1 out of range [0..%2].").arg(idx).arg(arraySandbox_.size() - 1), true);
            return;
        }
        const std::string removed = arraySandbox_[idx];
        arraySandbox_.removeAt(idx);
        arrLogLabel_->setText(QString("removeAt(%1) removed '%2' and shifted trailing elements left.").arg(idx).arg(QString::fromStdString(removed)));
        refreshArrayView();
    });

    connect(resizeBtn, &QPushButton::clicked, this, [this]() {
        const int newCap = arrResizeSpin_->value();
        arraySandbox_.resize(newCap);
        arrLogLabel_->setText(QString("Manually resized buffer to capacity %1.").arg(newCap));
        refreshArrayView();
    });

    connect(clearBtn, &QPushButton::clicked, this, [this]() {
        arraySandbox_.clear();
        arrLogLabel_->setText("Cleared array elements (size = 0, capacity retained).");
        refreshArrayView();
    });

    return page;
}

QWidget* DsaLabWidget::buildLinkedListTab() {
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setSpacing(12);

    auto* topBar = new QHBoxLayout();
    listModeCombo_ = new QComboBox(page);
    listModeCombo_->addItems({"Live Campus Item Repository (Read-Only View)", "Interactive Linked List Sandbox"});
    topBar->addWidget(new QLabel("Source:", page));
    topBar->addWidget(listModeCombo_, 1);
    layout->addLayout(topBar);

    auto* controls = new QGroupBox("Singly Linked List Operations (Sandbox Mode)", page);
    auto* row = new QHBoxLayout(controls);
    listIdEdit_ = new QLineEdit(page);
    listIdEdit_->setPlaceholderText("Item ID (e.g. ITM-203)");
    listNameEdit_ = new QLineEdit(page);
    listNameEdit_->setPlaceholderText("Item Name (e.g. AirPods Case)");

    auto* addHeadBtn = new QPushButton("Insert Beginning", page);
    addHeadBtn->setProperty("variant", "primary");
    auto* addTailBtn = new QPushButton("Insert End", page);
    addTailBtn->setProperty("variant", "accent");
    auto* searchBtn = new QPushButton("Search ID", page);
    auto* updateBtn = new QPushButton("Update Name", page);
    auto* deleteBtn = new QPushButton("Delete ID", page);
    deleteBtn->setProperty("variant", "danger");

    row->addWidget(listIdEdit_);
    row->addWidget(listNameEdit_);
    row->addWidget(addHeadBtn);
    row->addWidget(addTailBtn);
    row->addWidget(searchBtn);
    row->addWidget(updateBtn);
    row->addWidget(deleteBtn);
    layout->addWidget(controls);

    listStatsLabel_ = new QLabel(page);
    listStatsLabel_->setObjectName("CardTitle");
    layout->addWidget(listStatsLabel_);

    listLogLabel_ = new QLabel(page);
    listLogLabel_->setObjectName("CardMuted");
    layout->addWidget(listLogLabel_);

    listChainView_ = new QPlainTextEdit(page);
    listChainView_->setReadOnly(true);
    listChainView_->setStyleSheet("font-family: Consolas, monospace; font-size: 12px;");
    layout->addWidget(listChainView_, 1);

    auto ensureSandbox = [this]() {
        if (listModeCombo_->currentIndex() == 0) {
            listModeCombo_->setCurrentIndex(1);
        }
    };

    connect(listModeCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]() {
        refreshLinkedListView();
    });

    connect(addHeadBtn, &QPushButton::clicked, this, [=]() {
        ensureSandbox();
        const std::string id = listIdEdit_->text().trimmed().toStdString();
        const std::string name = listNameEdit_->text().trimmed().toStdString();
        if (id.empty() || name.empty()) {
            emit notifyUser("Provide both Item ID and Name.", true);
            return;
        }
        if (listSandbox_.searchById(id) != nullptr) {
            emit notifyUser("Duplicate ID in sandbox list.", true);
            return;
        }
        Item item{id, name, "Other", "", "Campus", "2026-12-10", "Lost", "Active", "Student", "student@campus.edu", true};
        listSandbox_.insertAtBeginning(item);
        listLogLabel_->setText(QString("insertAtBeginning(%1) completed in O(1).").arg(QString::fromStdString(id)));
        refreshLinkedListView();
    });

    connect(addTailBtn, &QPushButton::clicked, this, [=]() {
        ensureSandbox();
        const std::string id = listIdEdit_->text().trimmed().toStdString();
        const std::string name = listNameEdit_->text().trimmed().toStdString();
        if (id.empty() || name.empty()) {
            emit notifyUser("Provide both Item ID and Name.", true);
            return;
        }
        if (listSandbox_.searchById(id) != nullptr) {
            emit notifyUser("Duplicate ID in sandbox list.", true);
            return;
        }
        Item item{id, name, "Other", "", "Campus", "2026-12-10", "Found", "Active", "Student", "student@campus.edu", true};
        listSandbox_.insertAtEnd(item);
        listLogLabel_->setText(QString("insertAtEnd(%1) traversed to tail and linked new node.").arg(QString::fromStdString(id)));
        refreshLinkedListView();
    });

    connect(searchBtn, &QPushButton::clicked, this, [this]() {
        const std::string id = listIdEdit_->text().trimmed().toStdString();
        if (id.empty()) {
            emit notifyUser("Enter an Item ID to search.", true);
            return;
        }
        const Item* found = (listModeCombo_->currentIndex() == 0)
                                ? service_->itemList().searchById(id)
                                : listSandbox_.searchById(id);
        if (found) {
            listLogLabel_->setText(QString("Found %1 -> '%2' (%3, %4)")
                                       .arg(QString::fromStdString(found->id),
                                            QString::fromStdString(found->name),
                                            QString::fromStdString(found->type),
                                            QString::fromStdString(found->status)));
        } else {
            listLogLabel_->setText(QString("Item ID '%1' was not found during linked-list traversal.").arg(QString::fromStdString(id)));
        }
    });

    connect(updateBtn, &QPushButton::clicked, this, [=]() {
        ensureSandbox();
        const std::string id = listIdEdit_->text().trimmed().toStdString();
        const std::string name = listNameEdit_->text().trimmed().toStdString();
        if (id.empty() || name.empty()) {
            emit notifyUser("Provide Item ID and new Name to update.", true);
            return;
        }
        Item* existing = listSandbox_.searchById(id);
        if (!existing) {
            emit notifyUser("Item ID not found in sandbox list.", true);
            return;
        }
        Item updated = *existing;
        updated.name = name;
        listSandbox_.updateById(id, updated);
        listLogLabel_->setText(QString("Updated node %1 in-place.").arg(QString::fromStdString(id)));
        refreshLinkedListView();
    });

    connect(deleteBtn, &QPushButton::clicked, this, [=]() {
        ensureSandbox();
        const std::string id = listIdEdit_->text().trimmed().toStdString();
        if (id.empty()) {
            emit notifyUser("Provide Item ID to delete.", true);
            return;
        }
        if (!listSandbox_.deleteById(id)) {
            emit notifyUser("Item ID not found in sandbox list.", true);
            return;
        }
        listLogLabel_->setText(QString("Deleted node %1 and freed heap memory.").arg(QString::fromStdString(id)));
        refreshLinkedListView();
    });

    return page;
}

QWidget* DsaLabWidget::buildStackTab() {
    auto* page = new QWidget(this);
    auto* split = new QHBoxLayout(page);
    split->setSpacing(14);

    // Left: Interactive Sandbox Stack
    auto* leftBox = new QGroupBox("Interactive LIFO Stack Sandbox", page);
    auto* leftLay = new QVBoxLayout(leftBox);
    auto* inputRow = new QHBoxLayout();
    stackPushEdit_ = new QLineEdit(page);
    stackPushEdit_->setPlaceholderText("Action text to push...");
    auto* pushBtn = new QPushButton("Push", page);
    pushBtn->setProperty("variant", "primary");
    auto* popBtn = new QPushButton("Pop", page);
    popBtn->setProperty("variant", "danger");
    auto* peekBtn = new QPushButton("Peek", page);
    inputRow->addWidget(stackPushEdit_, 1);
    inputRow->addWidget(pushBtn);
    inputRow->addWidget(popBtn);
    inputRow->addWidget(peekBtn);
    leftLay->addLayout(inputRow);

    stackSandboxLog_ = new QLabel("LIFO: Last Pushed = First Popped.", page);
    stackSandboxLog_->setObjectName("CardMuted");
    leftLay->addWidget(stackSandboxLog_);

    stackSandboxTable_ = new QTableWidget(page);
    stackSandboxTable_->setColumnCount(2);
    stackSandboxTable_->setHorizontalHeaderLabels({"Position", "Value"});
    stackSandboxTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    stackSandboxTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    leftLay->addWidget(stackSandboxTable_, 1);

    // Right: Live Campus Undo Stack
    auto* rightBox = new QGroupBox("Live Campus Activity && Undo Stack", page);
    auto* rightLay = new QVBoxLayout(rightBox);
    auto* liveBtns = new QHBoxLayout();
    auto* livePeekBtn = new QPushButton("Peek Top Activity", page);
    auto* liveUndoBtn = new QPushButton("Execute Real Undo (Pop & Reverse)", page);
    liveUndoBtn->setProperty("variant", "warning");
    liveBtns->addWidget(livePeekBtn);
    liveBtns->addWidget(liveUndoBtn);
    rightLay->addLayout(liveBtns);

    liveStackStatus_ = new QLabel(page);
    liveStackStatus_->setObjectName("CardMuted");
    liveStackStatus_->setWordWrap(true);
    rightLay->addWidget(liveStackStatus_);

    liveStackTable_ = new QTableWidget(page);
    liveStackTable_->setColumnCount(3);
    liveStackTable_->setHorizontalHeaderLabels({"Stack Pos", "Undoable?", "Activity"});
    liveStackTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    liveStackTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    rightLay->addWidget(liveStackTable_, 1);

    split->addWidget(leftBox, 1);
    split->addWidget(rightBox, 1);

    connect(pushBtn, &QPushButton::clicked, this, [this]() {
        const std::string val = stackPushEdit_->text().trimmed().toStdString();
        if (val.empty()) {
            emit notifyUser("Enter text before pushing onto stack.", true);
            return;
        }
        stackSandbox_.push(val);
        stackPushEdit_->clear();
        stackSandboxLog_->setText(QString("Pushed '%1' onto TOP.").arg(QString::fromStdString(val)));
        refreshStackView();
    });

    connect(popBtn, &QPushButton::clicked, this, [this]() {
        if (stackSandbox_.isEmpty()) {
            emit notifyUser("Stack Underflow prevented: Sandbox stack is empty.", true);
            stackSandboxLog_->setText("Pop blocked: stack is empty.");
            return;
        }
        const std::string popped = stackSandbox_.pop();
        stackSandboxLog_->setText(QString("Popped '%1' from TOP.").arg(QString::fromStdString(popped)));
        refreshStackView();
    });

    connect(peekBtn, &QPushButton::clicked, this, [this]() {
        if (stackSandbox_.isEmpty()) {
            emit notifyUser("Cannot peek: Sandbox stack is empty.", true);
            return;
        }
        stackSandboxLog_->setText(QString("TOP = '%1' (Size: %2)").arg(QString::fromStdString(stackSandbox_.peek())).arg(stackSandbox_.size()));
    });

    connect(livePeekBtn, &QPushButton::clicked, this, [this]() {
        ActionRecord top;
        if (!service_->peekTopActivity(top)) {
            emit notifyUser("Live activity stack is empty.", true);
            return;
        }
        liveStackStatus_->setText(QString("Top Activity: %1 [%2]")
                                      .arg(QString::fromStdString(top.description),
                                           top.undoable ? "Undoable" : "Audit Only"));
    });

    connect(liveUndoBtn, &QPushButton::clicked, this, [this]() {
        auto res = service_->undoLastAction();
        emit notifyUser(QString::fromStdString(res.message), !res.success);
        if (res.success) {
            emit campusDataModified();
        }
        refreshFromService();
    });

    return page;
}

QWidget* DsaLabWidget::buildQueueTab() {
    auto* page = new QWidget(this);
    auto* split = new QHBoxLayout(page);
    split->setSpacing(14);

    // Left: Sandbox FIFO Queue
    auto* leftBox = new QGroupBox("Interactive FIFO Queue Sandbox", page);
    auto* leftLay = new QVBoxLayout(leftBox);
    auto* row = new QHBoxLayout();
    queueEnqueueEdit_ = new QLineEdit(page);
    queueEnqueueEdit_->setPlaceholderText("Claim token to enqueue...");
    auto* enqBtn = new QPushButton("Enqueue (Rear)", page);
    enqBtn->setProperty("variant", "primary");
    auto* deqBtn = new QPushButton("Dequeue (Front)", page);
    deqBtn->setProperty("variant", "danger");
    auto* frontBtn = new QPushButton("Front / Peek", page);
    row->addWidget(queueEnqueueEdit_, 1);
    row->addWidget(enqBtn);
    row->addWidget(deqBtn);
    row->addWidget(frontBtn);
    leftLay->addLayout(row);

    queueSandboxLog_ = new QLabel("FIFO: First Enqueued = First Dequeued.", page);
    queueSandboxLog_->setObjectName("CardMuted");
    leftLay->addWidget(queueSandboxLog_);

    queueSandboxTable_ = new QTableWidget(page);
    queueSandboxTable_->setColumnCount(2);
    queueSandboxTable_->setHorizontalHeaderLabels({"Queue Position", "Entry"});
    queueSandboxTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    queueSandboxTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    leftLay->addWidget(queueSandboxTable_, 1);

    // Right: Live Campus Pending Claims Queue
    auto* rightBox = new QGroupBox("Live Campus Pending Claims Queue (Read-Only Inspector)", page);
    auto* rightLay = new QVBoxLayout(rightBox);
    liveQueueStatus_ = new QLabel(page);
    liveQueueStatus_->setObjectName("CardMuted");
    liveQueueStatus_->setWordWrap(true);
    rightLay->addWidget(liveQueueStatus_);

    liveQueueTable_ = new QTableWidget(page);
    liveQueueTable_->setColumnCount(4);
    liveQueueTable_->setHorizontalHeaderLabels({"Order", "Claim ID", "Item ID", "Claimant"});
    liveQueueTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    liveQueueTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    rightLay->addWidget(liveQueueTable_, 1);

    split->addWidget(leftBox, 1);
    split->addWidget(rightBox, 1);

    connect(enqBtn, &QPushButton::clicked, this, [this]() {
        const std::string val = queueEnqueueEdit_->text().trimmed().toStdString();
        if (val.empty()) {
            emit notifyUser("Enter a claim entry before enqueueing.", true);
            return;
        }
        queueSandbox_.enqueue(val);
        queueEnqueueEdit_->clear();
        queueSandboxLog_->setText(QString("Enqueued '%1' at REAR (Size: %2).").arg(QString::fromStdString(val)).arg(queueSandbox_.size()));
        refreshQueueView();
    });

    connect(deqBtn, &QPushButton::clicked, this, [this]() {
        if (queueSandbox_.isEmpty()) {
            emit notifyUser("Queue Underflow prevented: Queue is empty.", true);
            queueSandboxLog_->setText("Dequeue blocked: queue is empty.");
            return;
        }
        const std::string out = queueSandbox_.dequeue();
        queueSandboxLog_->setText(QString("Dequeued '%1' from FRONT.").arg(QString::fromStdString(out)));
        refreshQueueView();
    });

    connect(frontBtn, &QPushButton::clicked, this, [this]() {
        if (queueSandbox_.isEmpty()) {
            emit notifyUser("Cannot peek: Queue is empty.", true);
            return;
        }
        queueSandboxLog_->setText(QString("FRONT = '%1' (Size: %2)").arg(QString::fromStdString(queueSandbox_.front())).arg(queueSandbox_.size()));
    });

    return page;
}

QWidget* DsaLabWidget::buildBstTab() {
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setSpacing(10);

    auto* controls = new QGroupBox("Binary Search Tree (BST) Operations && Deletion Cases", page);
    auto* ctrlLay = new QVBoxLayout(controls);

    auto* row1 = new QHBoxLayout();
    bstKeyEdit_ = new QLineEdit(page);
    bstKeyEdit_->setPlaceholderText("Key (e.g. ITM-1010 or 50)");
    bstLabelEdit_ = new QLineEdit(page);
    bstLabelEdit_->setPlaceholderText("Label (optional)");

    auto* insBtn = new QPushButton("Insert", page);
    insBtn->setProperty("variant", "primary");
    auto* searchBtn = new QPushButton("Search", page);
    searchBtn->setProperty("variant", "accent");
    auto* delBtn = new QPushButton("Delete", page);
    delBtn->setProperty("variant", "danger");
    auto* minMaxBtn = new QPushButton("Min / Max", page);
    auto* syncBtn = new QPushButton("Sync Campus Items", page);

    row1->addWidget(bstKeyEdit_, 1);
    row1->addWidget(bstLabelEdit_, 1);
    row1->addWidget(insBtn);
    row1->addWidget(searchBtn);
    row1->addWidget(delBtn);
    row1->addWidget(minMaxBtn);
    row1->addWidget(syncBtn);
    ctrlLay->addLayout(row1);

    auto* row2 = new QHBoxLayout();
    auto* demoLeafBtn = new QPushButton("Demo Delete Case 1: Leaf", page);
    auto* demoOneBtn = new QPushButton("Demo Delete Case 2: One Child", page);
    auto* demoTwoBtn = new QPushButton("Demo Delete Case 3: Two Children", page);
    auto* clearBtn = new QPushButton("Clear", page);
    row2->addWidget(demoLeafBtn);
    row2->addWidget(demoOneBtn);
    row2->addWidget(demoTwoBtn);
    row2->addWidget(clearBtn);
    row2->addStretch();
    ctrlLay->addLayout(row2);
    layout->addWidget(controls);

    bstMetricsLabel_ = new QLabel(page);
    bstMetricsLabel_->setObjectName("CardTitle");
    layout->addWidget(bstMetricsLabel_);

    bstLogLabel_ = new QLabel(page);
    bstLogLabel_->setObjectName("CardMuted");
    layout->addWidget(bstLogLabel_);

    auto* scroll = new QScrollArea(page);
    scroll->setWidgetResizable(true);
    bstVisualizer_ = new TreeVisualizerWidget(page);
    scroll->setWidget(bstVisualizer_);
    layout->addWidget(scroll, 2);

    bstTraversalEdit_ = new QPlainTextEdit(page);
    bstTraversalEdit_->setReadOnly(true);
    bstTraversalEdit_->setMinimumHeight(64);
    bstTraversalEdit_->setMaximumHeight(92);
    bstTraversalEdit_->setStyleSheet("font-family: Consolas, monospace; font-size: 12px;");
    layout->addWidget(bstTraversalEdit_);

    connect(insBtn, &QPushButton::clicked, this, [this]() {
        const std::string key = bstKeyEdit_->text().trimmed().toStdString();
        if (key.empty()) {
            emit notifyUser("Enter a key to insert into BST.", true);
            return;
        }
        bstSandbox_.insert(key, bstLabelEdit_->text().trimmed().toStdString());
        bstHighlight_ = QString::fromStdString(key);
        bstLogLabel_->setText(QString("Inserted '%1' into BST.").arg(bstHighlight_));
        refreshBstView();
    });

    connect(searchBtn, &QPushButton::clicked, this, [this]() {
        const std::string key = bstKeyEdit_->text().trimmed().toStdString();
        if (key.empty()) {
            emit notifyUser("Enter a key to search in BST.", true);
            return;
        }
        int comps = 0;
        const bool found = bstSandbox_.search(key, &comps);
        bstHighlight_ = found ? QString::fromStdString(key) : QString();
        bstLogLabel_->setText(QString("BST Search('%1'): %2 after %3 comparison(s).")
                                  .arg(QString::fromStdString(key))
                                  .arg(found ? "FOUND" : "NOT FOUND")
                                  .arg(comps));
        refreshBstView();
    });

    connect(delBtn, &QPushButton::clicked, this, [this]() {
        const std::string key = bstKeyEdit_->text().trimmed().toStdString();
        if (key.empty()) {
            emit notifyUser("Enter a key to delete from BST.", true);
            return;
        }
        const std::string delCase = bstSandbox_.remove(key);
        bstHighlight_.clear();
        if (delCase == "NotFound") {
            emit notifyUser("Key not found in BST.", true);
        }
        bstLogLabel_->setText(QString("BST Delete('%1') -> Case: %2").arg(QString::fromStdString(key), QString::fromStdString(delCase)));
        refreshBstView();
    });

    connect(minMaxBtn, &QPushButton::clicked, this, [this]() {
        if (bstSandbox_.isEmpty()) {
            emit notifyUser("BST is empty.", true);
            return;
        }
        bstLogLabel_->setText(QString("Minimum Key: %1   |   Maximum Key: %2")
                                  .arg(QString::fromStdString(bstSandbox_.findMin()),
                                       QString::fromStdString(bstSandbox_.findMax())));
    });

    connect(syncBtn, &QPushButton::clicked, this, [this]() {
        bstSandbox_ = service_->bstIndex();
        bstHighlight_.clear();
        bstLogLabel_->setText("Synced BST sandbox with live Campus Item ID index.");
        refreshBstView();
    });

    connect(clearBtn, &QPushButton::clicked, this, [this]() {
        bstSandbox_.clear();
        bstHighlight_.clear();
        bstLogLabel_->setText("BST cleared.");
        refreshBstView();
    });

    connect(demoLeafBtn, &QPushButton::clicked, this, [this]() {
        bstSandbox_.clear();
        for (const char* k : {"50", "30", "70", "20", "40"}) bstSandbox_.insert(k);
        const std::string c = bstSandbox_.remove("20");
        bstHighlight_.clear();
        bstLogLabel_->setText(QString("Seeded [50,30,70,20,40] then deleted '20' -> Case: %1 (node had no children).").arg(QString::fromStdString(c)));
        refreshBstView();
    });

    connect(demoOneBtn, &QPushButton::clicked, this, [this]() {
        bstSandbox_.clear();
        for (const char* k : {"50", "30", "70", "20"}) bstSandbox_.insert(k);
        const std::string c = bstSandbox_.remove("30");
        bstHighlight_ = "20";
        bstLogLabel_->setText(QString("Seeded [50,30,70,20] then deleted '30' -> Case: %1 (child '20' promoted).").arg(QString::fromStdString(c)));
        refreshBstView();
    });

    connect(demoTwoBtn, &QPushButton::clicked, this, [this]() {
        bstSandbox_.clear();
        for (const char* k : {"50", "30", "70", "20", "40", "60", "80"}) bstSandbox_.insert(k);
        const std::string c = bstSandbox_.remove("30");
        bstHighlight_ = "40";
        bstLogLabel_->setText(QString("Seeded [50,30,70,20,40,60,80] then deleted '30' -> Case: %1 (replaced by inorder successor '40').").arg(QString::fromStdString(c)));
        refreshBstView();
    });

    return page;
}

QWidget* DsaLabWidget::buildAvlTab() {
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setSpacing(10);

    auto* controls = new QGroupBox("Self-Balancing AVL Tree && Rotation Lab (LL, RR, LR, RL)", page);
    auto* ctrlLay = new QVBoxLayout(controls);

    auto* row1 = new QHBoxLayout();
    avlKeyEdit_ = new QLineEdit(page);
    avlKeyEdit_->setPlaceholderText("Key (e.g. 10, 20, 30 or ITM-1010)");
    avlLabelEdit_ = new QLineEdit(page);
    avlLabelEdit_->setPlaceholderText("Label (optional)");

    auto* insBtn = new QPushButton("Insert", page);
    insBtn->setProperty("variant", "primary");
    auto* delBtn = new QPushButton("Delete", page);
    delBtn->setProperty("variant", "danger");
    auto* searchBtn = new QPushButton("Search", page);
    searchBtn->setProperty("variant", "accent");
    auto* syncBtn = new QPushButton("Sync Campus Items", page);
    auto* clearBtn = new QPushButton("Clear", page);

    row1->addWidget(avlKeyEdit_, 1);
    row1->addWidget(avlLabelEdit_, 1);
    row1->addWidget(insBtn);
    row1->addWidget(delBtn);
    row1->addWidget(searchBtn);
    row1->addWidget(syncBtn);
    row1->addWidget(clearBtn);
    ctrlLay->addLayout(row1);

    auto* row2 = new QHBoxLayout();
    auto* llBtn = new QPushButton("Demo LL Rotation (30->20->10)", page);
    auto* rrBtn = new QPushButton("Demo RR Rotation (10->20->30)", page);
    auto* lrBtn = new QPushButton("Demo LR Rotation (30->10->20)", page);
    auto* rlBtn = new QPushButton("Demo RL Rotation (10->30->20)", page);
    row2->addWidget(llBtn);
    row2->addWidget(rrBtn);
    row2->addWidget(lrBtn);
    row2->addWidget(rlBtn);
    row2->addStretch();
    ctrlLay->addLayout(row2);
    layout->addWidget(controls);

    avlMetricsLabel_ = new QLabel(page);
    avlMetricsLabel_->setObjectName("CardTitle");
    layout->addWidget(avlMetricsLabel_);

    avlLogLabel_ = new QLabel(page);
    avlLogLabel_->setObjectName("CardMuted");
    avlLogLabel_->setWordWrap(true);
    layout->addWidget(avlLogLabel_);

    auto* scroll = new QScrollArea(page);
    scroll->setWidgetResizable(true);
    avlVisualizer_ = new TreeVisualizerWidget(page);
    scroll->setWidget(avlVisualizer_);
    layout->addWidget(scroll, 2);

    avlTraversalEdit_ = new QPlainTextEdit(page);
    avlTraversalEdit_->setReadOnly(true);
    avlTraversalEdit_->setMinimumHeight(64);
    avlTraversalEdit_->setMaximumHeight(82);
    avlTraversalEdit_->setStyleSheet("font-family: Consolas, monospace; font-size: 12px;");
    layout->addWidget(avlTraversalEdit_);

    connect(insBtn, &QPushButton::clicked, this, [this]() {
        const std::string key = avlKeyEdit_->text().trimmed().toStdString();
        if (key.empty()) {
            emit notifyUser("Enter a key to insert into AVL Tree.", true);
            return;
        }
        avlSandbox_.insert(key, avlLabelEdit_->text().trimmed().toStdString());
        avlHighlight_ = QString::fromStdString(key);
        avlLogLabel_->setText(QString("Inserted '%1'. Rotation triggered: %2")
                                  .arg(avlHighlight_, QString::fromStdString(avlSandbox_.lastRotation())));
        refreshAvlView();
    });

    connect(delBtn, &QPushButton::clicked, this, [this]() {
        const std::string key = avlKeyEdit_->text().trimmed().toStdString();
        if (key.empty()) {
            emit notifyUser("Enter a key to delete from AVL Tree.", true);
            return;
        }
        const bool ok = avlSandbox_.remove(key);
        avlHighlight_.clear();
        if (!ok) {
            emit notifyUser("Key not found in AVL Tree.", true);
        }
        avlLogLabel_->setText(ok ? QString("Deleted '%1'. Rebalance: %2")
                                       .arg(QString::fromStdString(key), QString::fromStdString(avlSandbox_.lastRotation()))
                                 : QString("Key '%1' not found.").arg(QString::fromStdString(key)));
        refreshAvlView();
    });

    connect(searchBtn, &QPushButton::clicked, this, [this]() {
        const std::string key = avlKeyEdit_->text().trimmed().toStdString();
        if (key.empty()) {
            emit notifyUser("Enter a key to search in AVL Tree.", true);
            return;
        }
        int comps = 0;
        const bool found = avlSandbox_.search(key, &comps);
        avlHighlight_ = found ? QString::fromStdString(key) : QString();
        avlLogLabel_->setText(QString("AVL Search('%1'): %2 in %3 comparison(s) (O(log n) guaranteed).")
                                  .arg(QString::fromStdString(key))
                                  .arg(found ? "FOUND" : "NOT FOUND")
                                  .arg(comps));
        refreshAvlView();
    });

    connect(syncBtn, &QPushButton::clicked, this, [this]() {
        avlSandbox_ = service_->avlIndex();
        avlHighlight_.clear();
        avlLogLabel_->setText("Synced AVL Tree with live Campus Item ID index.");
        refreshAvlView();
    });

    connect(clearBtn, &QPushButton::clicked, this, [this]() {
        avlSandbox_.clear();
        avlHighlight_.clear();
        avlLogLabel_->setText("AVL Tree cleared.");
        refreshAvlView();
    });

    auto runRotationDemo = [this](const char* a, const char* b, const char* c, const QString& explanation) {
        avlSandbox_.clear();
        avlSandbox_.insert(a);
        avlSandbox_.insert(b);
        avlSandbox_.insert(c);
        avlHighlight_ = QString::fromUtf8(b);
        avlLogLabel_->setText(QString("%1 -> Rotation Applied: %2")
                                  .arg(explanation, QString::fromStdString(avlSandbox_.lastRotation())));
        refreshAvlView();
    };

    connect(llBtn, &QPushButton::clicked, this, [=]() {
        runRotationDemo("30", "20", "10", "LL Imbalance (BF=+2 at 30, left-heavy): single Right Rotation restores balance with 20 as root");
    });
    connect(rrBtn, &QPushButton::clicked, this, [=]() {
        runRotationDemo("10", "20", "30", "RR Imbalance (BF=-2 at 10, right-heavy): single Left Rotation restores balance with 20 as root");
    });
    connect(lrBtn, &QPushButton::clicked, this, [=]() {
        runRotationDemo("30", "10", "20", "LR Imbalance (BF=+2 at 30, BF=-1 at 10): Left Rotate 10 then Right Rotate 30 -> 20 becomes root");
    });
    connect(rlBtn, &QPushButton::clicked, this, [=]() {
        runRotationDemo("10", "30", "20", "RL Imbalance (BF=-2 at 10, BF=+1 at 30): Right Rotate 30 then Left Rotate 10 -> 20 becomes root");
    });

    return page;
}

QWidget* DsaLabWidget::buildSearchSortTab() {
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setSpacing(12);

    auto* searchBox = new QGroupBox("Linear Search vs BST Search (Live Campus Records)", page);
    auto* sLay = new QVBoxLayout(searchBox);
    auto* sRow = new QHBoxLayout();
    searchIdEdit_ = new QLineEdit(page);
    searchIdEdit_->setPlaceholderText("Enter Item ID (e.g., ITM-1007)");
    auto* runSearchBtn = new QPushButton("Compare Linear vs BST Search", page);
    runSearchBtn->setProperty("variant", "accent");
    sRow->addWidget(searchIdEdit_, 1);
    sRow->addWidget(runSearchBtn);
    sLay->addLayout(sRow);

    searchResultLabel_ = new QLabel("Enter an Item ID to measure exact key comparisons in Linear Search vs BST Search.", page);
    searchResultLabel_->setObjectName("CardMuted");
    searchResultLabel_->setWordWrap(true);
    sLay->addWidget(searchResultLabel_);
    layout->addWidget(searchBox);

    auto* sortBox = new QGroupBox("Manual Sorting Algorithms (Bubble Sort vs Selection Sort)", page);
    auto* sortLay = new QVBoxLayout(sortBox);
    auto* sortRow = new QHBoxLayout();
    sortAlgoCombo_ = new QComboBox(page);
    sortAlgoCombo_->addItems({"Bubble Sort", "Selection Sort"});
    sortFieldCombo_ = new QComboBox(page);
    sortFieldCombo_->addItems({"Item ID", "Item Name", "Report Date", "Category", "Status"});
    sortOrderCombo_ = new QComboBox(page);
    sortOrderCombo_->addItems({"Ascending", "Descending"});
    auto* runSortBtn = new QPushButton("Run Sort", page);
    runSortBtn->setProperty("variant", "primary");

    sortRow->addWidget(sortAlgoCombo_);
    sortRow->addWidget(sortFieldCombo_);
    sortRow->addWidget(sortOrderCombo_);
    sortRow->addWidget(runSortBtn);
    sortRow->addStretch();
    sortLay->addLayout(sortRow);

    sortMetricsLabel_ = new QLabel(page);
    sortMetricsLabel_->setObjectName("CardTitle");
    sortLay->addWidget(sortMetricsLabel_);

    sortResultTable_ = new QTableWidget(page);
    sortResultTable_->setColumnCount(6);
    sortResultTable_->setHorizontalHeaderLabels({"ID", "Name", "Category", "Date", "Type", "Status"});
    sortResultTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    sortResultTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    sortResultTable_->setAlternatingRowColors(true);
    sortLay->addWidget(sortResultTable_, 1);

    layout->addWidget(sortBox, 1);

    connect(runSearchBtn, &QPushButton::clicked, this, &DsaLabWidget::runSearchComparison);
    connect(runSortBtn, &QPushButton::clicked, this, &DsaLabWidget::runSortBenchmark);

    return page;
}

void DsaLabWidget::refreshFromService() {
    bstSandbox_ = service_->bstIndex();
    avlSandbox_ = service_->avlIndex();
    refreshArrayView();
    refreshLinkedListView();
    refreshStackView();
    refreshQueueView();
    refreshBstView();
    refreshAvlView();
    runSortBenchmark();
}

void DsaLabWidget::refreshArrayView() {
    arrStatsLabel_->setText(QString("Size: %1   |   Capacity: %2   |   Total Resizes: %3")
                                .arg(arraySandbox_.size())
                                .arg(arraySandbox_.capacity())
                                .arg(arraySandbox_.resizeCount()));
    arrTable_->setRowCount(arraySandbox_.capacity());
    for (int i = 0; i < arraySandbox_.capacity(); ++i) {
        auto* idxItem = new QTableWidgetItem(QString::number(i));
        const bool used = (i < arraySandbox_.size());
        auto* stateItem = new QTableWidgetItem(used ? "Occupied" : "Free Capacity");
        auto* valItem = new QTableWidgetItem(used ? QString::fromStdString(arraySandbox_[i]) : "—");
        if (!used) {
            stateItem->setForeground(QColor("#64748B"));
            valItem->setForeground(QColor("#475569"));
        } else {
            stateItem->setForeground(QColor("#22D3EE"));
        }
        arrTable_->setItem(i, 0, idxItem);
        arrTable_->setItem(i, 1, stateItem);
        arrTable_->setItem(i, 2, valItem);
    }
}

void DsaLabWidget::refreshLinkedListView() {
    const bool liveMode = (listModeCombo_->currentIndex() == 0);
    const dsa::SinglyLinkedList<Item>& src = liveMode ? service_->itemList() : listSandbox_;
    dsa::DynamicArray<Item> arr = src.toArray();

    listStatsLabel_->setText(QString("%1 — Node Count: %2")
                                 .arg(liveMode ? "Live Authoritative SinglyLinkedList<Item>" : "Interactive Sandbox List")
                                 .arg(src.count()));

    QString chain = "HEAD\n";
    for (int i = 0; i < arr.size(); ++i) {
        chain += QString("  -> [Node %1 | ID: %2 | Name: %3 | %4 | %5]\n")
                     .arg(i)
                     .arg(QString::fromStdString(arr[i].id),
                          QString::fromStdString(arr[i].name),
                          QString::fromStdString(arr[i].type),
                          QString::fromStdString(arr[i].status));
    }
    chain += "  -> NULL";
    listChainView_->setPlainText(chain);
}

void DsaLabWidget::refreshStackView() {
    dsa::DynamicArray<std::string> sb = stackSandbox_.toArray();
    stackSandboxTable_->setRowCount(sb.size());
    for (int i = 0; i < sb.size(); ++i) {
        stackSandboxTable_->setItem(i, 0, new QTableWidgetItem(i == 0 ? "TOP (0)" : QString::number(i)));
        stackSandboxTable_->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(sb[i])));
    }

    dsa::DynamicArray<ActionRecord> live = service_->getActivityHistory();
    liveStackTable_->setRowCount(live.size());
    for (int i = 0; i < live.size(); ++i) {
        liveStackTable_->setItem(i, 0, new QTableWidgetItem(i == 0 ? "TOP" : QString::number(i)));
        auto* undoItem = new QTableWidgetItem(live[i].undoable ? "Yes" : "Audit");
        undoItem->setForeground(QColor(live[i].undoable ? "#10B981" : "#94A3B8"));
        liveStackTable_->setItem(i, 1, undoItem);
        liveStackTable_->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(live[i].description)));
    }
    liveStackStatus_->setText(QString("Live Stack Size: %1").arg(live.size()));
}

void DsaLabWidget::refreshQueueView() {
    dsa::DynamicArray<std::string> sb = queueSandbox_.toArray();
    queueSandboxTable_->setRowCount(sb.size());
    for (int i = 0; i < sb.size(); ++i) {
        QString pos = QString::number(i + 1);
        if (i == 0) pos += " (FRONT)";
        if (i == sb.size() - 1) pos += " (REAR)";
        queueSandboxTable_->setItem(i, 0, new QTableWidgetItem(pos));
        queueSandboxTable_->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(sb[i])));
    }

    dsa::DynamicArray<Claim> pending = service_->getPendingClaims();
    liveQueueTable_->setRowCount(pending.size());
    for (int i = 0; i < pending.size(); ++i) {
        QString order = QString("#%1").arg(i + 1);
        if (i == 0) order += " (NEXT)";
        liveQueueTable_->setItem(i, 0, new QTableWidgetItem(order));
        liveQueueTable_->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(pending[i].claimId)));
        liveQueueTable_->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(pending[i].itemId)));
        liveQueueTable_->setItem(i, 3, new QTableWidgetItem(QString::fromStdString(pending[i].claimantName)));
    }
    liveQueueStatus_->setText(QString("Pending Claims in FIFO Queue: %1").arg(pending.size()));
}

void DsaLabWidget::refreshBstView() {
    bstMetricsLabel_->setText(
        QString("Nodes: %1   |   Height: %2   |   Min: %3   |   Max: %4")
            .arg(bstSandbox_.size())
            .arg(bstSandbox_.height())
            .arg(bstSandbox_.isEmpty() ? "—" : QString::fromStdString(bstSandbox_.findMin()))
            .arg(bstSandbox_.isEmpty() ? "—" : QString::fromStdString(bstSandbox_.findMax())));

    bstVisualizer_->setTreeData(bstSandbox_.getVisualNodes(), false, bstHighlight_);

    const QString text = QString("Inorder (Sorted): %1\nPreorder:         %2\nPostorder:        %3")
                             .arg(joinArray(bstSandbox_.inorder()),
                                  joinArray(bstSandbox_.preorder()),
                                  joinArray(bstSandbox_.postorder()));
    bstTraversalEdit_->setPlainText(text);
}

void DsaLabWidget::refreshAvlView() {
    avlMetricsLabel_->setText(
        QString("Nodes: %1   |   Height: %2   |   Total Rotations: %3   |   Last Rotation: %4")
            .arg(avlSandbox_.size())
            .arg(avlSandbox_.height())
            .arg(avlSandbox_.rotationCount())
            .arg(QString::fromStdString(avlSandbox_.lastRotation())));

    avlVisualizer_->setTreeData(avlSandbox_.getVisualNodes(), true, avlHighlight_);

    const QString text = QString("Inorder (Sorted): %1\nPreorder:         %2\nPostorder:        %3")
                             .arg(joinArray(avlSandbox_.inorder()),
                                  joinArray(avlSandbox_.preorder()),
                                  joinArray(avlSandbox_.postorder()));
    avlTraversalEdit_->setPlainText(text);
}

void DsaLabWidget::runSearchComparison() {
    const std::string targetId = searchIdEdit_->text().trimmed().toStdString();
    if (targetId.empty()) {
        emit notifyUser("Enter an Item ID to compare Linear Search vs BST Search.", true);
        return;
    }
    int linearComp = 0;
    int bstComp = 0;
    Item found;
    const bool ok = service_->compareIdSearch(targetId, linearComp, bstComp, found);
    if (ok) {
        searchResultLabel_->setText(
            QString("FOUND %1 ('%2', %3, %4)  —  Linear Search: %5 comparisons (O(n))  |  BST Search: %6 comparisons (O(h))")
                .arg(QString::fromStdString(found.id),
                     QString::fromStdString(found.name),
                     QString::fromStdString(found.type),
                     QString::fromStdString(found.status))
                .arg(linearComp)
                .arg(bstComp));
    } else {
        searchResultLabel_->setText(
            QString("NOT FOUND '%1'  —  Linear Search: %2 comparisons  |  BST Search: %3 comparisons")
                .arg(QString::fromStdString(targetId))
                .arg(linearComp)
                .arg(bstComp));
    }
}

void DsaLabWidget::runSortBenchmark() {
    dsa::DynamicArray<Item> items = service_->getAllItems();
    dsa::SortField field = dsa::SortField::ById;
    switch (sortFieldCombo_->currentIndex()) {
        case 0: field = dsa::SortField::ById; break;
        case 1: field = dsa::SortField::ByName; break;
        case 2: field = dsa::SortField::ByDate; break;
        case 3: field = dsa::SortField::ByCategory; break;
        case 4: field = dsa::SortField::ByStatus; break;
    }
    const bool asc = (sortOrderCombo_->currentIndex() == 0);
    const bool useBubble = (sortAlgoCombo_->currentIndex() == 0);

    int comparisons = 0;
    int swaps = 0;
    if (useBubble) {
        dsa::Sorting::bubbleSort(items, field, asc, comparisons, swaps);
    } else {
        dsa::Sorting::selectionSort(items, field, asc, comparisons, swaps);
    }

    sortMetricsLabel_->setText(
        QString("%1 by %2 (%3) on %4 items  —  Comparisons: %5  |  Swaps: %6")
            .arg(sortAlgoCombo_->currentText(),
                 sortFieldCombo_->currentText(),
                 sortOrderCombo_->currentText())
            .arg(items.size())
            .arg(comparisons)
            .arg(swaps));

    sortResultTable_->setRowCount(items.size());
    for (int i = 0; i < items.size(); ++i) {
        sortResultTable_->setItem(i, 0, new QTableWidgetItem(QString::fromStdString(items[i].id)));
        sortResultTable_->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(items[i].name)));
        sortResultTable_->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(items[i].category)));
        sortResultTable_->setItem(i, 3, new QTableWidgetItem(QString::fromStdString(items[i].reportDate)));
        sortResultTable_->setItem(i, 4, new QTableWidgetItem(QString::fromStdString(items[i].type)));
        sortResultTable_->setItem(i, 5, new QTableWidgetItem(QString::fromStdString(items[i].status)));
    }
}

} // namespace campus::ui
