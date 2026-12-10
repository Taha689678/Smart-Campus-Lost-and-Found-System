#pragma once

#include "DynamicArray.h"
#include <stdexcept>

namespace campus::dsa {

/**
 * @brief Custom LIFO Stack implemented with a singly linked node chain.
 *
 * Used for recent activity tracking and reversible undo operations.
 * All primary operations (push, pop, peek) run in O(1) time.
 */
template <typename T>
class CustomStack {
public:
    struct Node {
        T data;
        Node* next;
        explicit Node(const T& value, Node* nextNode = nullptr)
            : data(value), next(nextNode) {}
    };

    CustomStack() : top_(nullptr), size_(0) {}

    CustomStack(const CustomStack& other) : top_(nullptr), size_(0) {
        DynamicArray<T> items = other.toArray(); // top to bottom
        for (int i = items.size() - 1; i >= 0; --i) {
            push(items[i]);
        }
    }

    CustomStack& operator=(const CustomStack& other) {
        if (this == &other) {
            return *this;
        }
        clear();
        DynamicArray<T> items = other.toArray();
        for (int i = items.size() - 1; i >= 0; --i) {
            push(items[i]);
        }
        return *this;
    }

    ~CustomStack() {
        clear();
    }

    // Pushes a new element onto the top of the stack (O(1)).
    void push(const T& value) {
        top_ = new Node(value, top_);
        ++size_;
    }

    // Removes and returns the top element; throws if stack is empty.
    T pop() {
        if (isEmpty()) {
            throw std::runtime_error("Cannot pop from an empty stack.");
        }
        Node* oldTop = top_;
        T value = oldTop->data;
        top_ = oldTop->next;
        delete oldTop;
        --size_;
        return value;
    }

    // Returns a const reference to the top element without removing it.
    const T& peek() const {
        if (isEmpty()) {
            throw std::runtime_error("Cannot peek an empty stack.");
        }
        return top_->data;
    }

    T& peek() {
        if (isEmpty()) {
            throw std::runtime_error("Cannot peek an empty stack.");
        }
        return top_->data;
    }

    // Returns all elements from top to bottom for display.
    DynamicArray<T> toArray() const {
        DynamicArray<T> result(size_ > 0 ? size_ : 8);
        Node* current = top_;
        while (current != nullptr) {
            result.pushBack(current->data);
            current = current->next;
        }
        return result;
    }

    void clear() {
        while (top_ != nullptr) {
            Node* nextNode = top_->next;
            delete top_;
            top_ = nextNode;
        }
        size_ = 0;
    }

    bool isEmpty() const { return top_ == nullptr; }
    int size() const { return size_; }

private:
    Node* top_;
    int size_;
};

} // namespace campus::dsa
