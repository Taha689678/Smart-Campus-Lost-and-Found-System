#pragma once

#include "DynamicArray.h"
#include "TreeVisualNode.h"
#include <algorithm>
#include <string>

namespace campus::dsa {

/**
 * @brief Custom Self-Balancing AVL Tree keyed by Item ID.
 *
 * Guarantees O(log n) search, insertion, and deletion height bounds by
 * maintaining |balanceFactor(node)| <= 1 via LL, RR, LR, and RL rotations.
 * Logs every rotation event for transparent educational inspection in DSA Lab.
 */
class AVLTree {
public:
    struct Node {
        std::string key;
        std::string label;
        int height;
        Node* left;
        Node* right;

        Node(const std::string& k, const std::string& l)
            : key(k), label(l), height(1), left(nullptr), right(nullptr) {}
    };

    AVLTree() : root_(nullptr), size_(0), rotationCount_(0), lastRotation_("None (Tree Balanced)") {}

    AVLTree(const AVLTree& other)
        : root_(nullptr), size_(other.size_), rotationCount_(other.rotationCount_),
          lastRotation_(other.lastRotation_) {
        root_ = cloneSubtree(other.root_);
    }

    AVLTree& operator=(const AVLTree& other) {
        if (this == &other) {
            return *this;
        }
        clear();
        root_ = cloneSubtree(other.root_);
        size_ = other.size_;
        rotationCount_ = other.rotationCount_;
        lastRotation_ = other.lastRotation_;
        return *this;
    }

    ~AVLTree() {
        clear();
    }

    void insert(const std::string& key, const std::string& label = "") {
        lastRotation_ = "None (Balanced)";
        bool inserted = false;
        root_ = insertRec(root_, key, label, inserted);
        if (inserted) {
            ++size_;
        }
    }

    bool remove(const std::string& key) {
        lastRotation_ = "None (Balanced)";
        bool removed = false;
        root_ = removeRec(root_, key, removed);
        if (removed) {
            --size_;
        }
        return removed;
    }

    bool search(const std::string& key, int* comparisonsOut = nullptr) const {
        int comparisons = 0;
        const bool found = searchRec(root_, key, comparisons);
        if (comparisonsOut != nullptr) {
            *comparisonsOut = comparisons;
        }
        return found;
    }

    DynamicArray<std::string> inorder() const {
        DynamicArray<std::string> out;
        inorderRec(root_, out);
        return out;
    }

    DynamicArray<std::string> preorder() const {
        DynamicArray<std::string> out;
        preorderRec(root_, out);
        return out;
    }

    DynamicArray<std::string> postorder() const {
        DynamicArray<std::string> out;
        postorderRec(root_, out);
        return out;
    }

    int height() const { return nodeHeight(root_); }
    int size() const { return size_; }
    bool isEmpty() const { return root_ == nullptr; }
    int rotationCount() const { return rotationCount_; }
    const std::string& lastRotation() const { return lastRotation_; }

    void clear() {
        destroySubtree(root_);
        root_ = nullptr;
        size_ = 0;
        rotationCount_ = 0;
        lastRotation_ = "None (Empty Tree)";
    }

    DynamicArray<TreeNodeVisual> getVisualNodes() const {
        DynamicArray<TreeNodeVisual> nodes;
        int inorderCounter = 0;
        collectVisualRec(root_, "", false, 0, inorderCounter, nodes);
        return nodes;
    }

private:
    Node* root_;
    int size_;
    int rotationCount_;
    std::string lastRotation_;

    static int nodeHeight(const Node* node) {
        return node != nullptr ? node->height : 0;
    }

    static int balanceFactor(const Node* node) {
        return node != nullptr ? (nodeHeight(node->left) - nodeHeight(node->right)) : 0;
    }

    static void updateHeight(Node* node) {
        if (node != nullptr) {
            node->height = 1 + std::max(nodeHeight(node->left), nodeHeight(node->right));
        }
    }

    // Right Rotation (resolves Left-Left heavy imbalance).
    Node* rotateRight(Node* y) {
        Node* x = y->left;
        Node* T2 = x->right;

        x->right = y;
        y->left = T2;

        updateHeight(y);
        updateHeight(x);
        ++rotationCount_;
        return x;
    }

    // Left Rotation (resolves Right-Right heavy imbalance).
    Node* rotateLeft(Node* x) {
        Node* y = x->right;
        Node* T2 = y->left;

        y->left = x;
        x->right = T2;

        updateHeight(x);
        updateHeight(y);
        ++rotationCount_;
        return y;
    }

    Node* rebalanceAfterInsert(Node* node, const std::string& insertedKey) {
        updateHeight(node);
        const int bf = balanceFactor(node);

        // LL Case: Left subtree is taller and insertedKey went into left->left
        if (bf > 1 && insertedKey < node->left->key) {
            lastRotation_ = "LL Rotation (Right Rotate at " + node->key + ")";
            return rotateRight(node);
        }
        // RR Case: Right subtree is taller and insertedKey went into right->right
        if (bf < -1 && insertedKey > node->right->key) {
            lastRotation_ = "RR Rotation (Left Rotate at " + node->key + ")";
            return rotateLeft(node);
        }
        // LR Case: Left subtree is taller and insertedKey went into left->right
        if (bf > 1 && insertedKey > node->left->key) {
            lastRotation_ = "LR Rotation (Left Rotate at " + node->left->key +
                            ", then Right Rotate at " + node->key + ")";
            node->left = rotateLeft(node->left);
            return rotateRight(node);
        }
        // RL Case: Right subtree is taller and insertedKey went into right->left
        if (bf < -1 && insertedKey < node->right->key) {
            lastRotation_ = "RL Rotation (Right Rotate at " + node->right->key +
                            ", then Left Rotate at " + node->key + ")";
            node->right = rotateRight(node->right);
            return rotateLeft(node);
        }
        return node;
    }

    Node* rebalanceAfterDelete(Node* node) {
        if (node == nullptr) {
            return nullptr;
        }
        updateHeight(node);
        const int bf = balanceFactor(node);

        // LL Case
        if (bf > 1 && balanceFactor(node->left) >= 0) {
            lastRotation_ = "LL Rotation on Delete (Right Rotate at " + node->key + ")";
            return rotateRight(node);
        }
        // LR Case
        if (bf > 1 && balanceFactor(node->left) < 0) {
            lastRotation_ = "LR Rotation on Delete (Left at " + node->left->key +
                            ", Right at " + node->key + ")";
            node->left = rotateLeft(node->left);
            return rotateRight(node);
        }
        // RR Case
        if (bf < -1 && balanceFactor(node->right) <= 0) {
            lastRotation_ = "RR Rotation on Delete (Left Rotate at " + node->key + ")";
            return rotateLeft(node);
        }
        // RL Case
        if (bf < -1 && balanceFactor(node->right) > 0) {
            lastRotation_ = "RL Rotation on Delete (Right at " + node->right->key +
                            ", Left at " + node->key + ")";
            node->right = rotateRight(node->right);
            return rotateLeft(node);
        }
        return node;
    }

    Node* insertRec(Node* node, const std::string& key, const std::string& label, bool& inserted) {
        if (node == nullptr) {
            inserted = true;
            return new Node(key, label);
        }
        if (key < node->key) {
            node->left = insertRec(node->left, key, label, inserted);
        } else if (key > node->key) {
            node->right = insertRec(node->right, key, label, inserted);
        } else {
            node->label = label;
            inserted = false;
            return node;
        }
        return rebalanceAfterInsert(node, key);
    }

    static Node* findMinNode(Node* node) {
        Node* current = node;
        while (current != nullptr && current->left != nullptr) {
            current = current->left;
        }
        return current;
    }

    Node* removeRec(Node* node, const std::string& key, bool& removed) {
        if (node == nullptr) {
            return nullptr;
        }
        if (key < node->key) {
            node->left = removeRec(node->left, key, removed);
        } else if (key > node->key) {
            node->right = removeRec(node->right, key, removed);
        } else {
            removed = true;
            if (node->left == nullptr || node->right == nullptr) {
                Node* child = (node->left != nullptr) ? node->left : node->right;
                delete node;
                return child;
            }
            Node* successor = findMinNode(node->right);
            node->key = successor->key;
            node->label = successor->label;
            bool nestedRemoved = false;
            node->right = removeRec(node->right, successor->key, nestedRemoved);
        }
        return rebalanceAfterDelete(node);
    }

    static bool searchRec(const Node* node, const std::string& key, int& comparisons) {
        if (node == nullptr) return false;
        ++comparisons;
        if (key == node->key) return true;
        if (key < node->key) return searchRec(node->left, key, comparisons);
        return searchRec(node->right, key, comparisons);
    }

    static void inorderRec(const Node* node, DynamicArray<std::string>& out) {
        if (node == nullptr) return;
        inorderRec(node->left, out);
        out.pushBack(node->key);
        inorderRec(node->right, out);
    }

    static void preorderRec(const Node* node, DynamicArray<std::string>& out) {
        if (node == nullptr) return;
        out.pushBack(node->key);
        preorderRec(node->left, out);
        preorderRec(node->right, out);
    }

    static void postorderRec(const Node* node, DynamicArray<std::string>& out) {
        if (node == nullptr) return;
        postorderRec(node->left, out);
        postorderRec(node->right, out);
        out.pushBack(node->key);
    }

    static Node* cloneSubtree(const Node* node) {
        if (node == nullptr) return nullptr;
        Node* copy = new Node(node->key, node->label);
        copy->height = node->height;
        copy->left = cloneSubtree(node->left);
        copy->right = cloneSubtree(node->right);
        return copy;
    }

    static void destroySubtree(Node* node) {
        if (node == nullptr) return;
        destroySubtree(node->left);
        destroySubtree(node->right);
        delete node;
    }

    static void collectVisualRec(const Node* node, const std::string& parentKey,
                                 bool isLeft, int depth, int& inorderCounter,
                                 DynamicArray<TreeNodeVisual>& out) {
        if (node == nullptr) return;
        collectVisualRec(node->left, node->key, true, depth + 1, inorderCounter, out);

        TreeNodeVisual visual;
        visual.key = node->key;
        visual.label = node->label;
        visual.parentKey = parentKey;
        visual.isLeftChild = isLeft;
        visual.depth = depth;
        visual.height = node->height;
        visual.balanceFactor = balanceFactor(node);
        visual.inorderIndex = inorderCounter++;
        out.pushBack(visual);

        collectVisualRec(node->right, node->key, false, depth + 1, inorderCounter, out);
    }
};

} // namespace campus::dsa
