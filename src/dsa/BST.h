#pragma once

#include "DynamicArray.h"
#include "TreeVisualNode.h"
#include <algorithm>
#include <string>

namespace campus::dsa {

/**
 * @brief Custom Binary Search Tree (BST) keyed by Item ID.
 *
 * Maintained as a secondary search index synchronized with the primary
 * SinglyLinkedList repository. Supports insert, search, all three delete
 * cases (leaf, one child, two children), inorder/preorder/postorder
 * traversals, and min/max lookup.
 */
class BinarySearchTree {
public:
    struct Node {
        std::string key;   // Item ID
        std::string label; // Item Name (kept synchronized on update)
        Node* left;
        Node* right;

        Node(const std::string& k, const std::string& l)
            : key(k), label(l), left(nullptr), right(nullptr) {}
    };

    BinarySearchTree() : root_(nullptr), size_(0) {}

    BinarySearchTree(const BinarySearchTree& other) : root_(nullptr), size_(other.size_) {
        root_ = cloneSubtree(other.root_);
    }

    BinarySearchTree& operator=(const BinarySearchTree& other) {
        if (this == &other) {
            return *this;
        }
        clear();
        root_ = cloneSubtree(other.root_);
        size_ = other.size_;
        return *this;
    }

    ~BinarySearchTree() {
        clear();
    }

    void insert(const std::string& key, const std::string& label = "") {
        bool inserted = false;
        root_ = insertRec(root_, key, label, inserted);
        if (inserted) {
            ++size_;
        }
    }

    bool search(const std::string& key, int* comparisonsOut = nullptr) const {
        int comparisons = 0;
        const bool found = searchRec(root_, key, comparisons);
        if (comparisonsOut != nullptr) {
            *comparisonsOut = comparisons;
        }
        return found;
    }

    // Removes key and returns which BST deletion case occurred:
    // "Leaf", "OneChild", "TwoChildren", or "NotFound".
    std::string remove(const std::string& key) {
        std::string deletionCase = "NotFound";
        bool removed = false;
        root_ = removeRec(root_, key, deletionCase, removed);
        if (removed) {
            --size_;
        }
        return deletionCase;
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

    std::string findMin() const {
        if (root_ == nullptr) {
            return "";
        }
        Node* minNode = findMinNode(root_);
        return minNode != nullptr ? minNode->key : "";
    }

    std::string findMax() const {
        if (root_ == nullptr) {
            return "";
        }
        Node* current = root_;
        while (current->right != nullptr) {
            current = current->right;
        }
        return current->key;
    }

    int height() const { return heightRec(root_); }
    int size() const { return size_; }
    bool isEmpty() const { return root_ == nullptr; }

    void clear() {
        destroySubtree(root_);
        root_ = nullptr;
        size_ = 0;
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

    static Node* cloneSubtree(const Node* node) {
        if (node == nullptr) {
            return nullptr;
        }
        Node* copy = new Node(node->key, node->label);
        copy->left = cloneSubtree(node->left);
        copy->right = cloneSubtree(node->right);
        return copy;
    }

    static void destroySubtree(Node* node) {
        if (node == nullptr) {
            return;
        }
        destroySubtree(node->left);
        destroySubtree(node->right);
        delete node;
    }

    static Node* insertRec(Node* node, const std::string& key, const std::string& label, bool& inserted) {
        if (node == nullptr) {
            inserted = true;
            return new Node(key, label);
        }
        if (key < node->key) {
            node->left = insertRec(node->left, key, label, inserted);
        } else if (key > node->key) {
            node->right = insertRec(node->right, key, label, inserted);
        } else {
            // Key already exists: synchronize label metadata
            node->label = label;
            inserted = false;
        }
        return node;
    }

    static bool searchRec(const Node* node, const std::string& key, int& comparisons) {
        if (node == nullptr) {
            return false;
        }
        ++comparisons;
        if (key == node->key) {
            return true;
        }
        if (key < node->key) {
            return searchRec(node->left, key, comparisons);
        }
        return searchRec(node->right, key, comparisons);
    }

    static Node* findMinNode(Node* node) {
        Node* current = node;
        while (current != nullptr && current->left != nullptr) {
            current = current->left;
        }
        return current;
    }

    static Node* removeRec(Node* node, const std::string& key, std::string& deletionCase, bool& removed) {
        if (node == nullptr) {
            return nullptr;
        }
        if (key < node->key) {
            node->left = removeRec(node->left, key, deletionCase, removed);
        } else if (key > node->key) {
            node->right = removeRec(node->right, key, deletionCase, removed);
        } else {
            removed = true;
            // Case 1: Leaf node (no children)
            if (node->left == nullptr && node->right == nullptr) {
                if (deletionCase == "NotFound") {
                    deletionCase = "Leaf";
                }
                delete node;
                return nullptr;
            }
            // Case 2: One child (right only or left only)
            if (node->left == nullptr) {
                if (deletionCase == "NotFound") {
                    deletionCase = "OneChild";
                }
                Node* temp = node->right;
                delete node;
                return temp;
            }
            if (node->right == nullptr) {
                if (deletionCase == "NotFound") {
                    deletionCase = "OneChild";
                }
                Node* temp = node->left;
                delete node;
                return temp;
            }
            // Case 3: Two children -> replace with inorder successor (smallest in right subtree)
            if (deletionCase == "NotFound") {
                deletionCase = "TwoChildren";
            }
            Node* successor = findMinNode(node->right);
            node->key = successor->key;
            node->label = successor->label;
            std::string nestedCase = "Nested";
            bool nestedRemoved = false;
            node->right = removeRec(node->right, successor->key, nestedCase, nestedRemoved);
        }
        return node;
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

    static int heightRec(const Node* node) {
        if (node == nullptr) return 0;
        return 1 + std::max(heightRec(node->left), heightRec(node->right));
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
        visual.height = heightRec(node);
        visual.balanceFactor = heightRec(node->left) - heightRec(node->right);
        visual.inorderIndex = inorderCounter++;
        out.pushBack(visual);

        collectVisualRec(node->right, node->key, false, depth + 1, inorderCounter, out);
    }
};

} // namespace campus::dsa
