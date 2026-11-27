#pragma once

#include "UnqPtr.h"

namespace ownership_detail {
struct SharedControl {
    std::size_t count = 1;
    void (*dispose)(SharedControl*) noexcept;
};

template<class U>
struct SharedOwner final : SharedControl {
    UnqPtr<U> owner;
    explicit SharedOwner(UnqPtr<U>&& source) noexcept
        : SharedControl{1, [](SharedControl* control) noexcept {
              delete static_cast<SharedOwner*>(control);
          }}, owner(std::move(source)) {}
};
}

template<class T>
class ShrdPtr {
    template<class U> friend class ShrdPtr;
    using Type = std::remove_extent_t<T>;
    Type* view_ = nullptr;
    ownership_detail::SharedControl* control_ = nullptr;

public:
    ShrdPtr() noexcept = default;
    ShrdPtr(std::nullptr_t) noexcept {}

    template<class U, std::enable_if_t<ownership_detail::compatible<U, T>, int> = 0>
    explicit ShrdPtr(UnqPtr<U>&& owner) : view_(owner.get()) {
        // При сбое выделения записи объект остаётся под управлением UnqPtr.
        if (view_) control_ = new ownership_detail::SharedOwner<U>(std::move(owner));
    }

    template<class U, std::enable_if_t<ownership_detail::compatible<
        std::conditional_t<std::is_array_v<T>, U[], U>, T>, int> = 0>
    explicit ShrdPtr(U* pointer)
        : ShrdPtr(UnqPtr<std::conditional_t<std::is_array_v<T>, U[], U>>(pointer)) {}

    ShrdPtr(const ShrdPtr& other) noexcept
        : view_(other.view_), control_(other.control_) {
        if (control_) ++control_->count;
    }

    ShrdPtr(ShrdPtr&& other) noexcept { swap(other); }

    template<class U, std::enable_if_t<ownership_detail::compatible<U, T>, int> = 0>
    ShrdPtr(const ShrdPtr<U>& other) noexcept
        : view_(other.view_), control_(other.control_) {
        if (control_) ++control_->count;
    }

    template<class U, std::enable_if_t<ownership_detail::compatible<U, T>, int> = 0>
    ShrdPtr(ShrdPtr<U>&& other) noexcept
        : view_(std::exchange(other.view_, nullptr)),
          control_(std::exchange(other.control_, nullptr)) {}

    ShrdPtr& operator=(ShrdPtr other) noexcept {
        // Новый владелец уже создан. Старый освободится при выходе из функции.
        swap(other);
        return *this;
    }

    ~ShrdPtr() {
        if (control_ && --control_->count == 0) control_->dispose(control_);
    }

    void swap(ShrdPtr& other) noexcept {
        std::swap(view_, other.view_);
        std::swap(control_, other.control_);
    }

    Type* get() const noexcept { return view_; }
    Type& operator*() const noexcept { return *view_; }
    Type* operator->() const noexcept { return view_; }
    Type& operator[](std::ptrdiff_t index) const noexcept { return view_[index]; }
    std::size_t use_count() const noexcept { return control_ ? control_->count : 0; }

    void reset(std::nullptr_t = nullptr) noexcept { ShrdPtr{}.swap(*this); }

    template<class U, std::enable_if_t<ownership_detail::compatible<
        std::conditional_t<std::is_array_v<T>, U[], U>, T>, int> = 0>
    void reset(U* pointer) {
        if (view_ != pointer) ShrdPtr(pointer).swap(*this);
    }
};
