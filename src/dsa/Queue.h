#pragma once

#include "DynamicArray.h"
#include <stdexcept>

namespace campus::dsa {

/**
 * @brief Custom FIFO Queue implemented with front and rear linked pointers.
 *
 * Used for processing student ownership claims strictly in First-In,
 * First-Out order. Both enqueue and dequeue execute in O(1) time.
 */
template <typename T>
class CustomQueue {
public:
    struct Node {
        T data;
        Node* next;
        explicit Node(const T& value) : data(value), next(nullptr) {}
    };

    CustomQueue() : front_(nullptr), rear_(nullptr), size_(0) {}

    CustomQueue(const CustomQueue& other) : front_(nullptr), rear_(nullptr), size_(0) {
        Node* current = other.front_;
        while (current != nullptr) {
            enqueue(current->data);
            current = current->next;
        }
    }

    CustomQueue& operator=(const CustomQueue& other) {
        if (this == &other) {
            return *this;
        }
        clear();
        Node* current = other.front_;
        while (current != nullptr) {
            enqueue(current->data);
            current = current->next;
        }
        return *this;
    }

    ~CustomQueue() {
        clear();
    }

    // Adds an element to the back (rear) of the queue (O(1)).
    void enqueue(const T& value) {
        Node* newNode = new Node(value);
        if (rear_ == nullptr) {
            front_ = newNode;
            rear_ = newNode;
        } else {
            rear_->next = newNode;
            rear_ = newNode;
        }
        ++size_;
    }

    // Removes and returns the front element; throws if queue is empty (O(1)).
    T dequeue() {
        if (isEmpty()) {
            throw std::runtime_error("Cannot dequeue from an empty queue.");
        }
        Node* oldFront = front_;
        T value = oldFront->data;
        front_ = front_->next;
        if (front_ == nullptr) {
            rear_ = nullptr;
        }
        delete oldFront;
        --size_;
        return value;
    }

    // Returns the front element without removing it.
    const T& front() const {
        if (isEmpty()) {
            throw std::runtime_error("Cannot peek front of an empty queue.");
        }
        return front_->data;
    }

    T& front() {
        if (isEmpty()) {
            throw std::runtime_error("Cannot peek front of an empty queue.");
        }
        return front_->data;
    }

    // Returns all queued elements from front to rear for UI display.
    DynamicArray<T> toArray() const {
        DynamicArray<T> result(size_ > 0 ? size_ : 8);
        Node* current = front_;
        while (current != nullptr) {
            result.pushBack(current->data);
            current = current->next;
        }
        return result;
    }

    void clear() {
        while (front_ != nullptr) {
            Node* nextNode = front_->next;
            delete front_;
            front_ = nextNode;
        }
        rear_ = nullptr;
        size_ = 0;
    }

    bool isEmpty() const { return front_ == nullptr; }
    int size() const { return size_; }

private:
    Node* front_;
    Node* rear_;
    int size_;
};

} // namespace campus::dsa
