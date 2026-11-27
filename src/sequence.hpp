#pragma once

#include "smart_ptr.hpp"

template<class T>
class Sequence {
    SmrtPtr<T>* elements_;
    std::size_t size_ = 0;
    std::size_t capacity_;

public:
    explicit Sequence(std::size_t capacity = 0)
        : elements_(capacity ? new SmrtPtr<T>[capacity] : nullptr),
          capacity_(capacity) {}

    Sequence(const Sequence&) = delete;
    Sequence& operator=(const Sequence&) = delete;
    ~Sequence() { delete[] elements_; }

    void push(SmrtPtr<T> value) {
        if (size_ == capacity_) {
            // Сбой выделения нового массива оставляет контейнер в прежнем состоянии.
            constexpr auto limit = static_cast<std::size_t>(-1) / sizeof(SmrtPtr<T>);
            if (capacity_ >= limit) throw std::length_error("Sequence capacity");
            const auto capacity = capacity_ == 0 ? 1 :
                                  capacity_ > limit / 2 ? limit : capacity_ * 2;
            auto* expanded = new SmrtPtr<T>[capacity];
            for (std::size_t i = 0; i < size_; ++i)
                expanded[i] = std::move(elements_[i]);
            delete[] elements_;
            elements_ = expanded;
            capacity_ = capacity;
        }
        elements_[size_++] = std::move(value);
    }

    SmrtPtr<T> at(std::size_t index) const {
        if (index >= size_) throw std::out_of_range("Sequence index");
        // Возвращаем владельца, чтобы элемент мог пережить контейнер.
        return elements_[index];
    }

    std::size_t size() const noexcept { return size_; }
};
