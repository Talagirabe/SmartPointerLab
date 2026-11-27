#pragma once

#include <cstddef>
#include <type_traits>
#include <utility>

namespace ownership_detail {
// Массивы допускают добавление const, но не преобразование Derived[] в Base[].
template<class From, class To>
inline constexpr bool compatible = std::is_array_v<From> == std::is_array_v<To> &&
    (std::is_array_v<To>
        ? std::is_convertible_v<std::remove_extent_t<From>(*)[], std::remove_extent_t<To>(*)[]>
        : std::is_convertible_v<From*, To*>);
}

template<class T>
class UnqPtr {
    template<class U> friend class UnqPtr;
    using Type = std::remove_extent_t<T>;
    Type* view_ = nullptr;
    const volatile void* original_ = nullptr;
    void (*destroy_)(const volatile void*) noexcept = nullptr;

    template<class U>
    void adopt(U* pointer) noexcept {
        view_ = pointer;
        original_ = pointer;
        // После преобразования к базовому типу view_ может изменить адрес.
        // Удаляем исходный объект по его типу и адресу при принятии владения.
        destroy_ = [](const volatile void* address) noexcept {
            auto* original = static_cast<U*>(const_cast<void*>(address));
            if constexpr (std::is_array_v<T>) delete[] original;
            else delete original;
        };
    }

public:
    UnqPtr() noexcept = default;
    UnqPtr(std::nullptr_t) noexcept {}

    template<class U, std::enable_if_t<ownership_detail::compatible<
        std::conditional_t<std::is_array_v<T>, U[], U>, T>, int> = 0>
    explicit UnqPtr(U* pointer) noexcept { adopt(pointer); }

    UnqPtr(const UnqPtr&) = delete;
    UnqPtr& operator=(const UnqPtr&) = delete;

    UnqPtr(UnqPtr&& other) noexcept { swap(other); }

    template<class U, std::enable_if_t<ownership_detail::compatible<U, T>, int> = 0>
    UnqPtr(UnqPtr<U>&& other) noexcept
        : view_(other.view_), original_(other.original_), destroy_(other.destroy_) {
        other.release();
    }

    UnqPtr& operator=(UnqPtr&& other) noexcept {
        if (this != &other) UnqPtr(std::move(other)).swap(*this);
        return *this;
    }

    ~UnqPtr() { if (original_) destroy_(original_); }

    void swap(UnqPtr& other) noexcept {
        std::swap(view_, other.view_);
        std::swap(original_, other.original_);
        std::swap(destroy_, other.destroy_);
    }

    Type* get() const noexcept { return view_; }
    Type& operator*() const noexcept { return *view_; }
    Type* operator->() const noexcept { return view_; }
    Type& operator[](std::ptrdiff_t index) const noexcept { return view_[index]; }

    // Вызывающий получает текущий указатель и отвечает за корректное удаление.
    Type* release() noexcept {
        original_ = nullptr;
        destroy_ = nullptr;
        return std::exchange(view_, nullptr);
    }

    void reset(std::nullptr_t = nullptr) noexcept { UnqPtr{}.swap(*this); }

    template<class U, std::enable_if_t<ownership_detail::compatible<
        std::conditional_t<std::is_array_v<T>, U[], U>, T>, int> = 0>
    void reset(U* pointer) noexcept {
        if (view_ != pointer) UnqPtr(pointer).swap(*this);
    }
};
