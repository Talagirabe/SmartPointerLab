#pragma once

#include "ShrdPtr.h"

#include <stdexcept>

template<class T> class MemorySpan;

template<class T>
class MsPtr {
    friend class MemorySpan<T>;
    ShrdPtr<T[]> owner_;
    T* begin_;
    std::ptrdiff_t size_;
    std::ptrdiff_t index_;

    MsPtr(ShrdPtr<T[]> owner, std::ptrdiff_t size, std::ptrdiff_t index) noexcept
        : owner_(std::move(owner)), begin_(owner_.get()), size_(size), index_(index) {}

    void advance(std::ptrdiff_t offset) {
        // Проверяем смещение до сложения и до вычисления адреса элемента.
        if (offset < -index_ || offset > size_ - index_)
            throw std::out_of_range("MsPtr offset");
        index_ += offset;
    }

public:
    // Копия курсора удерживает массив, если курсор получен через locate.
    MsPtr(const MsPtr&) noexcept = default;
    MsPtr& operator=(const MsPtr&) noexcept = default;

    // Заимствованный диапазон: все три адреса должны относиться к одному
    // живому массиву. Включается позиция сразу после последнего элемента.
    MsPtr(T* current, T* begin, T* end) : begin_(begin), size_(0), index_(0) {
        if (!begin || !current || !end || end < begin || current < begin || current > end)
            throw std::out_of_range("MsPtr range");
        size_ = end - begin;
        index_ = current - begin;
    }

    MsPtr& operator++() { advance(1); return *this; }
    MsPtr& operator--() { advance(-1); return *this; }
    MsPtr operator++(int) { auto previous = *this; ++*this; return previous; }
    MsPtr operator--(int) { auto previous = *this; --*this; return previous; }

    MsPtr operator+(int offset) const {
        if (offset < 0) throw std::out_of_range("MsPtr negative offset");
        auto result = *this;
        result.advance(offset);
        return result;
    }

    MsPtr operator-(int offset) const {
        if (offset < 0) throw std::out_of_range("MsPtr negative offset");
        auto result = *this;
        result.advance(-static_cast<std::ptrdiff_t>(offset));
        return result;
    }

    T* operator->() const {
        if (index_ == size_) throw std::out_of_range("MsPtr at end");
        return begin_ + index_;
    }

    T& operator*() const { return *operator->(); }

    bool operator==(const MsPtr& other) const noexcept {
        return begin_ + index_ == other.begin_ + other.index_;
    }

    bool operator!=(const MsPtr& other) const noexcept { return !(*this == other); }
};
