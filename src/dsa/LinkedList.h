#pragma once

#include "DynamicArray.h"
#include <string>

namespace campus::dsa {

/**
 * @brief Custom Singly Linked List used as the authoritative item repository.
 *
 * Each node holds an item record and a pointer to the next node.
 * Supports O(1) insertion at beginning, O(n) insertion at end, O(n) search
 * by item ID, in-place update, deletion, traversal, and record counting.
 */
template <typename T>
class SinglyLinkedList {
public:
    struct Node {
        T data;
        Node* next;
        explicit Node(const T& value) : data(value), next(nullptr) {}
    };

    SinglyLinkedList() : head_(nullptr), count_(0) {}

    SinglyLinkedList(const SinglyLinkedList& other) : head_(nullptr), count_(0) {
        Node* current = other.head_;
        while (current != nullptr) {
            insertAtEnd(current->data);
            current = current->next;
        }
    }

    SinglyLinkedList& operator=(const SinglyLinkedList& other) {
        if (this == &other) {
            return *this;
        }
        clear();
        Node* current = other.head_;
        while (current != nullptr) {
            insertAtEnd(current->data);
            current = current->next;
        }
        return *this;
    }

    ~SinglyLinkedList() {
        clear();
    }

    // Inserts a new node at the head of the list (O(1)).
    void insertAtBeginning(const T& item) {
        Node* newNode = new Node(item);
        newNode->next = head_;
        head_ = newNode;
        ++count_;
    }

    // Inserts a new node at the tail of the list (O(n) traversal to tail).
    void insertAtEnd(const T& item) {
        Node* newNode = new Node(item);
        if (head_ == nullptr) {
            head_ = newNode;
        } else {
            Node* current = head_;
            while (current->next != nullptr) {
                current = current->next;
            }
            current->next = newNode;
        }
        ++count_;
    }

    // Searches linearly by matching node->data.id == id.
    T* searchById(const std::string& id) {
        Node* current = head_;
        while (current != nullptr) {
            if (current->data.id == id) {
                return &(current->data);
            }
            current = current->next;
        }
        return nullptr;
    }

    const T* searchById(const std::string& id) const {
        Node* current = head_;
        while (current != nullptr) {
            if (current->data.id == id) {
                return &(current->data);
            }
            current = current->next;
        }
        return nullptr;
    }

    // Updates the record whose ID matches; returns false if not found.
    bool updateById(const std::string& id, const T& updated) {
        Node* current = head_;
        while (current != nullptr) {
            if (current->data.id == id) {
                current->data = updated;
                return true;
            }
            current = current->next;
        }
        return false;
    }

    // Deletes the first node matching id and frees its memory; returns false if missing.
    bool deleteById(const std::string& id) {
        if (head_ == nullptr) {
            return false;
        }
        if (head_->data.id == id) {
            Node* toDelete = head_;
            head_ = head_->next;
            delete toDelete;
            --count_;
            return true;
        }
        Node* prev = head_;
        Node* current = head_->next;
        while (current != nullptr) {
            if (current->data.id == id) {
                prev->next = current->next;
                delete current;
                --count_;
                return true;
            }
            prev = current;
            current = current->next;
        }
        return false;
    }

    // Traverses the entire list and returns a snapshot in a DynamicArray.
    DynamicArray<T> toArray() const {
        DynamicArray<T> result(count_ > 0 ? count_ : 8);
        Node* current = head_;
        while (current != nullptr) {
            result.pushBack(current->data);
            current = current->next;
        }
        return result;
    }

    // Removes all nodes and releases heap memory.
    void clear() {
        Node* current = head_;
        while (current != nullptr) {
            Node* nextNode = current->next;
            delete current;
            current = nextNode;
        }
        head_ = nullptr;
        count_ = 0;
    }

    int count() const { return count_; }
    bool isEmpty() const { return head_ == nullptr; }
    const Node* head() const { return head_; }

private:
    Node* head_;
    int count_;
};

} // namespace campus::dsa
