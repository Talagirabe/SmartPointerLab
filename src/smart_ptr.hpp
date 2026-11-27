#pragma once

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>

template<class T> class SmrtPtr;
template<class T, class... Args> SmrtPtr<T> makeSmrt(Args&&... args);

namespace smart_detail {
struct Entry {
    std::size_t references = 1;
    Entry* previous = nullptr;
    Entry* next = nullptr;
    void (*destroy)(Entry*) noexcept;
};

// Общий реестр объектов всех типов. Записи исключаются за O(1).
inline Entry* first = nullptr;
inline std::size_t liveObjects = 0;
inline std::size_t liveBytes = 0;

template<class T>
struct Stored final : Entry {
    T object;

    template<class... Args>
    explicit Stored(Args&&... args)
        : Entry{1, nullptr, nullptr, &dispose},
          object(std::forward<Args>(args)...) {
        next = first;
        if (first) first->previous = this;
        first = this;
        ++liveObjects;
        liveBytes += sizeof(Stored);
    }

    static void dispose(Entry* entry) noexcept {
        auto* stored = static_cast<Stored*>(entry);
        // Сначала исключаем запись: деструктор объекта может освободить другие записи.
        if (stored->previous) stored->previous->next = stored->next;
        else first = stored->next;
        if (stored->next) stored->next->previous = stored->previous;
        --liveObjects;
        liveBytes -= sizeof(Stored);
        delete stored;
    }
};
}

template<class T>
class SmrtPtr {
    template<class U> friend class SmrtPtr;
    template<class U, class... Args>
    friend SmrtPtr<U> makeSmrt(Args&&... args);

    // При преобразовании к базовому типу меняется адрес доступа.
    // Запись продолжает владеть полным объектом.
    T* view_ = nullptr;
    smart_detail::Entry* entry_ = nullptr;

    SmrtPtr(T* view, smart_detail::Entry* entry) noexcept
        : view_(view), entry_(entry) {}

public:
    SmrtPtr() noexcept = default;
    SmrtPtr(const SmrtPtr& other) noexcept : SmrtPtr(other.view_, other.entry_) {
        if (entry_) ++entry_->references;
    }
    SmrtPtr(SmrtPtr&& other) noexcept : SmrtPtr(other.view_, other.entry_) {
        other.view_ = nullptr;
        other.entry_ = nullptr;
    }

    template<class U, std::enable_if_t<std::is_convertible_v<U*, T*>, int> = 0>
    SmrtPtr(const SmrtPtr<U>& other) noexcept : SmrtPtr(other.view_, other.entry_) {
        if (entry_) ++entry_->references;
    }

    template<class U, std::enable_if_t<std::is_convertible_v<U*, T*>, int> = 0>
    SmrtPtr(SmrtPtr<U>&& other) noexcept : SmrtPtr(other.view_, other.entry_) {
        other.view_ = nullptr;
        other.entry_ = nullptr;
    }

    ~SmrtPtr() {
        if (entry_ && --entry_->references == 0) entry_->destroy(entry_);
    }

    SmrtPtr& operator=(SmrtPtr other) noexcept {
        // Параметр уже удерживает новое владение и при выходе отпустит старое.
        swap(other);
        return *this;
    }

    void swap(SmrtPtr& other) noexcept {
        std::swap(view_, other.view_);
        std::swap(entry_, other.entry_);
    }

    void reset() noexcept { SmrtPtr{}.swap(*this); }
    T* get() const noexcept { return view_; }
    explicit operator bool() const noexcept { return view_ != nullptr; }
    std::size_t use_count() const noexcept { return entry_ ? entry_->references : 0; }

    T* operator->() const {
        if (!view_) throw std::logic_error("empty SmrtPtr");
        return view_;
    }

    T& operator*() const { return *operator->(); }
};

template<class T, class... Args>
SmrtPtr<T> makeSmrt(Args&&... args) {
    auto* stored = new smart_detail::Stored<T>(std::forward<Args>(args)...);
    return SmrtPtr<T>(std::addressof(stored->object), stored);
}
