/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <type_traits>
#include <utility>

#include "hyper_core/assertion.hpp"
#include "hyper_core/non_null_ref_ptr.hpp"

namespace he::core {

template <typename T>
class RefPtr {
public:
    RefPtr() = default;
    RefPtr(std::nullptr_t) { }

    explicit RefPtr(T *ptr)
        : m_ptr(ptr)
    {
        ref();
    }

    ~RefPtr() { clear(); }

    RefPtr(const RefPtr &other)
        : m_ptr(other.m_ptr)
    {
        ref();
    }

    template <typename U>
        requires std::is_convertible_v<U *, T *>
    RefPtr(const RefPtr<U> &other)
        : m_ptr(other.as_ptr())
    {
        ref();
    }

    RefPtr &operator=(const RefPtr &other)
    {
        RefPtr ptr(other);
        ptr.swap(*this);
        return *this;
    }

    template <typename U>
        requires std::is_convertible_v<U *, T *>
    RefPtr &operator=(const RefPtr<U> &other)
    {
        RefPtr ptr(other);
        ptr.swap(*this);
        return *this;
    }

    RefPtr(RefPtr &&other) noexcept
        : m_ptr(other.leak())
    {
    }

    template <typename U>
        requires std::is_convertible_v<U *, T *>
    RefPtr(RefPtr<U> &&other) noexcept
        : m_ptr(other.leak())
    {
    }

    RefPtr &operator=(RefPtr &&other) noexcept
    {
        RefPtr ptr(std::move(other));
        ptr.swap(*this);
        return *this;
    }

    template <typename U>
        requires std::is_convertible_v<U *, T *>
    RefPtr &operator=(RefPtr<U> &&other) noexcept
    {
        RefPtr ptr(std::move(other));
        ptr.swap(*this);
        return *this;
    }

    template <typename U>
        requires std::is_convertible_v<U *, T *>
    RefPtr(const NonNullRefPtr<U> &other)
        : m_ptr(other.as_ptr())
    {
        ref();
    }

    template <typename U>
        requires std::is_convertible_v<U *, T *>
    RefPtr &operator=(const NonNullRefPtr<U> &other)
    {
        RefPtr ptr(other);
        ptr.swap(*this);
        return *this;
    }

    template <typename U>
        requires std::is_convertible_v<U *, T *>
    RefPtr(NonNullRefPtr<U> &&other) noexcept
        : m_ptr(other.leak())
    {
        HE_ASSERT(m_ptr != nullptr);
    }

    template <typename U>
        requires std::is_convertible_v<U *, T *>
    RefPtr &operator=(NonNullRefPtr<U> &&other) noexcept
    {
        RefPtr ptr(std::move(other));
        ptr.swap(*this);
        return *this;
    }

    void swap(RefPtr &other) noexcept { std::swap(m_ptr, other.m_ptr); }

    T *as_ptr() const { return m_ptr; }
    T *leak() { return std::exchange(m_ptr, nullptr); }

    NonNullRefPtr<T> into_non_null()
    {
        HE_ASSERT(m_ptr != nullptr);
        NonNullRefPtr<T> ptr(m_ptr);
        clear();
        return ptr;
    }

    T *operator->() const
    {
        HE_ASSERT(m_ptr != nullptr);
        return m_ptr;
    }

    T &operator*() const { return *operator->(); }

    explicit operator bool() const { return m_ptr != nullptr; }

    bool operator==(const T *other) const { return m_ptr == other; }

    template <typename U>
    bool operator==(const RefPtr<U> &other) const
    {
        return m_ptr == other.as_ptr();
    }

    template <typename U>
    bool operator==(const NonNullRefPtr<U> &other) const
    {
        return m_ptr == other.as_ptr();
    }

private:
    void ref()
    {
        if (m_ptr != nullptr) {
            m_ptr->ref();
        }
    }

    void clear()
    {
        if (T *ptr = std::exchange(m_ptr, nullptr)) {
            ptr->unref();
        }
    }

private:
    T *m_ptr = nullptr;
};

template <typename T, typename... Args>
RefPtr<T> make_ref(Args &&...args)
{
    return RefPtr<T>(new T(std::forward<Args>(args)...));
}

template <typename T>
RefPtr<T> adopt_ref(T *ptr)
{
    return RefPtr<T>(ptr);
}

} // namespace he::core
