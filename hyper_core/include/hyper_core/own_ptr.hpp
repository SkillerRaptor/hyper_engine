/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <type_traits>
#include <utility>

#include "hyper_core/assertion.hpp"
#include "hyper_core/non_null_own_ptr.hpp"

namespace he::core {

template <typename T>
class OwnPtr {
public:
    OwnPtr() = default;
    OwnPtr(std::nullptr_t) { }

    explicit OwnPtr(T *ptr)
        : m_ptr(ptr)
    {
    }

    ~OwnPtr() { clear(); }

    OwnPtr(const OwnPtr &) = delete;
    OwnPtr &operator=(const OwnPtr &) = delete;

    OwnPtr(OwnPtr &&other) noexcept
        : m_ptr(other.leak())
    {
    }

    template <typename U>
        requires std::is_convertible_v<U *, T *>
    OwnPtr(OwnPtr<U> &&other) noexcept
        : m_ptr(other.leak())
    {
    }

    OwnPtr &operator=(OwnPtr &&other) noexcept
    {
        OwnPtr ptr(std::move(other));
        ptr.swap(*this);
        return *this;
    }

    template <typename U>
        requires std::is_convertible_v<U *, T *>
    OwnPtr &operator=(OwnPtr<U> &&other) noexcept
    {
        OwnPtr ptr(std::move(other));
        ptr.swap(*this);
        return *this;
    }

    template <typename U>
        requires std::is_convertible_v<U *, T *>
    OwnPtr(NonNullOwnPtr<U> &&other) noexcept
        : m_ptr(other.leak())
    {
        HE_ASSERT(m_ptr != nullptr);
    }

    template <typename U>
        requires std::is_convertible_v<U *, T *>
    OwnPtr &operator=(NonNullOwnPtr<U> &&other) noexcept
    {
        OwnPtr ptr(std::move(other));
        ptr.swap(*this);
        return *this;
    }

    void swap(OwnPtr &other) noexcept { std::swap(m_ptr, other.m_ptr); }

    T *as_ptr() const { return m_ptr; }
    T *leak() { return std::exchange(m_ptr, nullptr); }

    NonNullOwnPtr<T> into_non_null()
    {
        HE_ASSERT(m_ptr != nullptr);
        return NonNullOwnPtr<T>(leak());
    }

    T *operator->() const
    {
        HE_ASSERT(m_ptr != nullptr);
        return m_ptr;
    }

    T &operator*() const
    {
        HE_ASSERT(m_ptr != nullptr);
        return *m_ptr;
    }

    explicit operator bool() const { return m_ptr != nullptr; }

    bool operator==(const T *other) const { return m_ptr == other; }

    template <typename U>
    bool operator==(const OwnPtr<U> &other) const
    {
        return m_ptr == other.as_ptr();
    }

    template <typename U>
    bool operator==(const NonNullOwnPtr<U> &other) const
    {
        return m_ptr == other.as_ptr();
    }

private:
    void clear()
    {
        static_assert(sizeof(T) > 0);
        delete std::exchange(m_ptr, nullptr);
    }

private:
    T *m_ptr = nullptr;
};

template <typename T, typename... Args>
OwnPtr<T> make_own(Args &&...args)
{
    return OwnPtr<T>(new T(std::forward<Args>(args)...));
}

template <typename T>
OwnPtr<T> adopt_own(T *ptr)
{
    return OwnPtr<T>(ptr);
}

} // namespace he::core
