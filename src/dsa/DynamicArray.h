#pragma once

#include <stdexcept>
#include <string>
#include <utility>

namespace campus::dsa {

/**
 * @brief Custom Dynamic Array implementation (manual heap-allocated buffer).
 *
 * Automatically doubles capacity when full and supports insertion at any index,
 * deletion at any index, element access, traversal, and explicit resizing.
 * Replaces std::vector across the entire application.
 */
template <typename T>
class DynamicArray {
public:
    explicit DynamicArray(int initialCapacity = 8)
        : data_(nullptr), size_(0), capacity_(initialCapacity > 0 ? initialCapacity : 8),
          resizeCount_(0) {
        data_ = new T[capacity_];
    }

    DynamicArray(const DynamicArray& other)
        : data_(new T[other.capacity_]), size_(other.size_), capacity_(other.capacity_),
          resizeCount_(other.resizeCount_) {
        for (int i = 0; i < size_; ++i) {
            data_[i] = other.data_[i];
        }
    }

    DynamicArray(DynamicArray&& other) noexcept
        : data_(other.data_), size_(other.size_), capacity_(other.capacity_),
          resizeCount_(other.resizeCount_) {
        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
        other.resizeCount_ = 0;
    }

    DynamicArray& operator=(const DynamicArray& other) {
        if (this == &other) {
            return *this;
        }
        T* newData = new T[other.capacity_];
        for (int i = 0; i < other.size_; ++i) {
            newData[i] = other.data_[i];
        }
        delete[] data_;
        data_ = newData;
        size_ = other.size_;
        capacity_ = other.capacity_;
        resizeCount_ = other.resizeCount_;
        return *this;
    }

    DynamicArray& operator=(DynamicArray&& other) noexcept {
        if (this == &other) {
            return *this;
        }
        delete[] data_;
        data_ = other.data_;
        size_ = other.size_;
        capacity_ = other.capacity_;
        resizeCount_ = other.resizeCount_;
        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
        other.resizeCount_ = 0;
        return *this;
    }

    ~DynamicArray() {
        delete[] data_;
    }

    // Appends an element to the end, doubling capacity if needed.
    void pushBack(const T& value) {
        if (size_ >= capacity_) {
            resize(capacity_ > 0 ? capacity_ * 2 : 8);
        }
        data_[size_++] = value;
    }

    // Inserts an element at [index], shifting subsequent elements right.
    void insertAt(int index, const T& value) {
        if (index < 0 || index > size_) {
            throw std::out_of_range("DynamicArray::insertAt index out of range");
        }
        if (size_ >= capacity_) {
            resize(capacity_ > 0 ? capacity_ * 2 : 8);
        }
        for (int i = size_; i > index; --i) {
            data_[i] = data_[i - 1];
        }
        data_[index] = value;
        ++size_;
    }

    // Deletes the element at [index], shifting subsequent elements left.
    void removeAt(int index) {
        if (index < 0 || index >= size_) {
            throw std::out_of_range("DynamicArray::removeAt index out of range");
        }
        for (int i = index; i < size_ - 1; ++i) {
            data_[i] = data_[i + 1];
        }
        --size_;
    }

    // Manually allocates a new buffer of newCapacity and copies elements over.
    void resize(int newCapacity) {
        if (newCapacity <= 0) {
            newCapacity = 1;
        }
        T* newData = new T[newCapacity];
        const int elementsToCopy = (size_ < newCapacity) ? size_ : newCapacity;
        for (int i = 0; i < elementsToCopy; ++i) {
            newData[i] = data_[i];
        }
        delete[] data_;
        data_ = newData;
        capacity_ = newCapacity;
        size_ = elementsToCopy;
        ++resizeCount_;
    }

    const T& get(int index) const {
        if (index < 0 || index >= size_) {
            throw std::out_of_range("DynamicArray::get index out of range");
        }
        return data_[index];
    }

    T& get(int index) {
        if (index < 0 || index >= size_) {
            throw std::out_of_range("DynamicArray::get index out of range");
        }
        return data_[index];
    }

    void set(int index, const T& value) {
        if (index < 0 || index >= size_) {
            throw std::out_of_range("DynamicArray::set index out of range");
        }
        data_[index] = value;
    }

    const T& operator[](int index) const { return get(index); }
    T& operator[](int index) { return get(index); }

    void clear() {
        size_ = 0;
    }

    int size() const { return size_; }
    int capacity() const { return capacity_; }
    bool isEmpty() const { return size_ == 0; }
    int resizeCount() const { return resizeCount_; }

private:
    T* data_;
    int size_;
    int capacity_;
    int resizeCount_;
};

} // namespace campus::dsa
