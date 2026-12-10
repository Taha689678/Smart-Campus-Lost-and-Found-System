#pragma once

#include "../dsa/AVLTree.h"
#include "../dsa/BST.h"
#include "../dsa/DynamicArray.h"
#include "../dsa/LinkedList.h"
#include "../dsa/Queue.h"
#include "../dsa/Stack.h"
#include "../services/CampusService.h"
#include "TreeVisualizerWidget.h"

#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QSpinBox>
#include <QTabWidget>
#include <QTableWidget>
#include <QWidget>

namespace campus::ui {

/**
 * @brief Interactive DSA Lab showcasing all manually implemented data structures
 *        and algorithms with live data, traces, and graphical tree rendering.
 */
class DsaLabWidget : public QWidget {
    Q_OBJECT

public:
    explicit DsaLabWidget(services::CampusService* service, QWidget* parent = nullptr);

    void refreshFromService();
    void selectTab(int index) { if (tabs_) tabs_->setCurrentIndex(index); }

signals:
    void notifyUser(const QString& message, bool isError);
    void campusDataModified();

private:
    services::CampusService* service_ = nullptr;
    QTabWidget* tabs_ = nullptr;

    // 1. Dynamic Array Sandbox (starts at capacity 4 to demonstrate doubling)
    dsa::DynamicArray<std::string> arraySandbox_;
    QLineEdit* arrValueEdit_ = nullptr;
    QSpinBox* arrIndexSpin_ = nullptr;
    QSpinBox* arrResizeSpin_ = nullptr;
    QLabel* arrStatsLabel_ = nullptr;
    QTableWidget* arrTable_ = nullptr;
    QLabel* arrLogLabel_ = nullptr;

    // 2. Singly Linked List Sandbox + Live Repo Inspector
    dsa::SinglyLinkedList<Item> listSandbox_;
    QComboBox* listModeCombo_ = nullptr;
    QLineEdit* listIdEdit_ = nullptr;
    QLineEdit* listNameEdit_ = nullptr;
    QLabel* listStatsLabel_ = nullptr;
    QPlainTextEdit* listChainView_ = nullptr;
    QLabel* listLogLabel_ = nullptr;

    // 3. Stack Sandbox + Live Activity Stack
    dsa::CustomStack<std::string> stackSandbox_;
    QLineEdit* stackPushEdit_ = nullptr;
    QLabel* stackSandboxLog_ = nullptr;
    QTableWidget* stackSandboxTable_ = nullptr;
    QTableWidget* liveStackTable_ = nullptr;
    QLabel* liveStackStatus_ = nullptr;

    // 4. Queue Sandbox + Live Pending Claims Queue
    dsa::CustomQueue<std::string> queueSandbox_;
    QLineEdit* queueEnqueueEdit_ = nullptr;
    QLabel* queueSandboxLog_ = nullptr;
    QTableWidget* queueSandboxTable_ = nullptr;
    QTableWidget* liveQueueTable_ = nullptr;
    QLabel* liveQueueStatus_ = nullptr;

    // 5. BST Lab
    dsa::BinarySearchTree bstSandbox_;
    QLineEdit* bstKeyEdit_ = nullptr;
    QLineEdit* bstLabelEdit_ = nullptr;
    QLabel* bstLogLabel_ = nullptr;
    QLabel* bstMetricsLabel_ = nullptr;
    QPlainTextEdit* bstTraversalEdit_ = nullptr;
    TreeVisualizerWidget* bstVisualizer_ = nullptr;
    QString bstHighlight_;

    // 6. AVL Lab
    dsa::AVLTree avlSandbox_;
    QLineEdit* avlKeyEdit_ = nullptr;
    QLineEdit* avlLabelEdit_ = nullptr;
    QLabel* avlLogLabel_ = nullptr;
    QLabel* avlMetricsLabel_ = nullptr;
    QPlainTextEdit* avlTraversalEdit_ = nullptr;
    TreeVisualizerWidget* avlVisualizer_ = nullptr;
    QString avlHighlight_;

    // 7. Searching & Sorting Lab
    QLineEdit* searchIdEdit_ = nullptr;
    QLabel* searchResultLabel_ = nullptr;
    QComboBox* sortAlgoCombo_ = nullptr;
    QComboBox* sortFieldCombo_ = nullptr;
    QComboBox* sortOrderCombo_ = nullptr;
    QLabel* sortMetricsLabel_ = nullptr;
    QTableWidget* sortResultTable_ = nullptr;

    QWidget* buildDynamicArrayTab();
    QWidget* buildLinkedListTab();
    QWidget* buildStackTab();
    QWidget* buildQueueTab();
    QWidget* buildBstTab();
    QWidget* buildAvlTab();
    QWidget* buildSearchSortTab();

    void refreshArrayView();
    void refreshLinkedListView();
    void refreshStackView();
    void refreshQueueView();
    void refreshBstView();
    void refreshAvlView();
    void runSearchComparison();
    void runSortBenchmark();
};

} // namespace campus::ui
