/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <type_traits>
#include <utility>

#include "hyper_core/assertion.hpp"

namespace he::core {

template <typename T>
class NonNullRefPtr {
public:
    NonNullRefPtr(std::nullptr_t) = delete;

    explicit NonNullRefPtr(T *ptr)
        : m_ptr(ptr)
    {
        HE_ASSERT(m_ptr != nullptr);
        m_ptr->ref();
    }

    ~NonNullRefPtr() { clear(); }

    NonNullRefPtr(const NonNullRefPtr &other)
        : NonNullRefPtr(other.as_ptr())
    {
    }

    template <typename U>
        requires std::is_convertible_v<U *, T *>
    NonNullRefPtr(const NonNullRefPtr<U> &other)
        : NonNullRefPtr(other.as_ptr())
    {
    }

    NonNullRefPtr &operator=(const NonNullRefPtr &other)
    {
        NonNullRefPtr ptr(other);
        ptr.swap(*this);
        return *this;
    }

    template <typename U>
        requires std::is_convertible_v<U *, T *>
    NonNullRefPtr &operator=(const NonNullRefPtr<U> &other)
    {
        NonNullRefPtr ptr(other);
        ptr.swap(*this);
        return *this;
    }

    NonNullRefPtr(NonNullRefPtr &&other) noexcept
        : m_ptr(other.leak())
    {
        HE_ASSERT(m_ptr != nullptr);
    }

    template <typename U>
        requires std::is_convertible_v<U *, T *>
    NonNullRefPtr(NonNullRefPtr<U> &&other) noexcept
        : m_ptr(other.leak())
    {
        HE_ASSERT(m_ptr != nullptr);
    }

    NonNullRefPtr &operator=(NonNullRefPtr &&other) noexcept
    {
        NonNullRefPtr ptr(std::move(other));
        ptr.swap(*this);
        return *this;
    }

    template <typename U>
        requires std::is_convertible_v<U *, T *>
    NonNullRefPtr &operator=(NonNullRefPtr<U> &&other) noexcept
    {
        NonNullRefPtr ptr(std::move(other));
        ptr.swap(*this);
        return *this;
    }

    void swap(NonNullRefPtr &other) noexcept { std::swap(m_ptr, other.m_ptr); }

    T *as_ptr() const
    {
        HE_ASSERT(m_ptr != nullptr);
        return m_ptr;
    }

    T *leak() { return std::exchange(m_ptr, nullptr); }

    T *operator->() const { return as_ptr(); }
    T &operator*() const { return *as_ptr(); }

    bool operator==(std::nullptr_t) const = delete;
    bool operator==(const T *other) const { return m_ptr == other; }

    template <typename U>
    bool operator==(const NonNullRefPtr<U> &other) const
    {
        return m_ptr == other.as_ptr();
    }

private:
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
NonNullRefPtr<T> make_non_null_ref(Args &&...args)
{
    return NonNullRefPtr<T>(new T(std::forward<Args>(args)...));
}

template <typename T>
NonNullRefPtr<T> adopt_non_null_ref(T *ptr)
{
    return NonNullRefPtr<T>(ptr);
}

} // namespace he::core
