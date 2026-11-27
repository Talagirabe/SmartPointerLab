#pragma once

#include "MsPtr.h"

template<class T>
class MemorySpan {
    ShrdPtr<T[]> data_;
    int size_ = 0;

    void checkIndex(int index) const {
        if (index < 0 || index >= size_) throw std::out_of_range("MemorySpan index");
    }

public:
    explicit MemorySpan(int size = 0) : size_(size) {
        if (size < 0) throw std::invalid_argument("MemorySpan size");
        if (size > 0) data_.reset(new T[size]{});
    }

    MemorySpan(const MemorySpan&) = delete;
    MemorySpan& operator=(const MemorySpan&) = delete;

    MemorySpan(MemorySpan&& other) noexcept
        : data_(std::move(other.data_)), size_(std::exchange(other.size_, 0)) {}

    MemorySpan& operator=(MemorySpan&& other) noexcept {
        if (this != &other) {
            data_ = std::move(other.data_);
            size_ = std::exchange(other.size_, 0);
        }
        return *this;
    }

    int get_size() const noexcept { return size_; }
    int get_capacity() const noexcept { return size_; }

    void set(int index, const T& value) {
        checkIndex(index);
        data_[index] = value;
    }

    // get и copy создают независимый объект. locate даёт доступ к оригиналу
    // и удерживает массив живым, даже если MemorySpan уже уничтожен.
    UnqPtr<T> get(int index) const {
        checkIndex(index);
        return UnqPtr<T>(new T(data_[index]));
    }

    ShrdPtr<T> copy(int index) const { return ShrdPtr<T>(get(index)); }

    MsPtr<T> locate(int index) {
        checkIndex(index);
        return MsPtr<T>(data_, size_, index);
    }
};
