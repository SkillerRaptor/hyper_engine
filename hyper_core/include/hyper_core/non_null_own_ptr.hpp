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
class NonNullOwnPtr {
public:
    NonNullOwnPtr() = delete;
    NonNullOwnPtr(std::nullptr_t) = delete;

    explicit NonNullOwnPtr(T *ptr)
        : m_ptr(ptr)
    {
        HE_ASSERT(m_ptr != nullptr);
    }

    ~NonNullOwnPtr() { clear(); }

    NonNullOwnPtr(const NonNullOwnPtr &) = delete;
    NonNullOwnPtr &operator=(const NonNullOwnPtr &) = delete;

    NonNullOwnPtr(NonNullOwnPtr &&other) noexcept
        : m_ptr(other.leak())
    {
        HE_ASSERT(m_ptr != nullptr);
    }

    template <typename U>
        requires std::is_convertible_v<U *, T *>
    NonNullOwnPtr(NonNullOwnPtr<U> &&other)
        : m_ptr(other.leak())
    {
        HE_ASSERT(m_ptr != nullptr);
    }

    NonNullOwnPtr &operator=(NonNullOwnPtr &&other) noexcept
    {
        NonNullOwnPtr ptr(std::move(other));
        ptr.swap(*this);
        return *this;
    }

    template <typename U>
        requires std::is_convertible_v<U *, T *>
    NonNullOwnPtr &operator=(NonNullOwnPtr<U> &&other)
    {
        NonNullOwnPtr ptr(std::move(other));
        ptr.swap(*this);
        return *this;
    }

    NonNullOwnPtr &operator=(std::nullptr_t) = delete;

    NonNullOwnPtr &operator=(T *) = delete;

    void swap(NonNullOwnPtr &other) noexcept { std::swap(m_ptr, other.m_ptr); }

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
    bool operator==(const NonNullOwnPtr<U> &other) const
    {
        return m_ptr == other.ptr();
    }

private:
    void clear()
    {
        static_assert(sizeof(T) > 0, "T has to be complete");
        const T *ptr = std::exchange(m_ptr, nullptr);
        delete ptr;
    }

private:
    T *m_ptr = nullptr;
};

template <typename T, typename... Args>
NonNullOwnPtr<T> make_non_null_own(Args &&...args)
{
    return NonNullOwnPtr<T>(new T(std::forward<Args>(args)...));
}

} // namespace he::core
