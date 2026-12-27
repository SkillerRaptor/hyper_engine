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

    OwnPtr(std::nullptr_t)
        : m_ptr(nullptr)
    {
    }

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
    OwnPtr(OwnPtr<U> &&other)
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
    OwnPtr &operator=(OwnPtr<U> &&other)
    {
        OwnPtr ptr(std::move(other));
        ptr.swap(*this);
        return *this;
    }

    template <typename U>

        requires std::is_convertible_v<U *, T *>
    OwnPtr(NonNullOwnPtr<U> &&other)
        : m_ptr(other.leak())
    {
        HE_ASSERT(m_ptr != nullptr);
    }

    template <typename U>
        requires std::is_convertible_v<U *, T *>
    OwnPtr &operator=(NonNullOwnPtr<U> &&other)
    {
        OwnPtr ptr(std::move(other));
        ptr.swap(*this);
        HE_ASSERT(m_ptr != nullptr);
        return *this;
    }

    OwnPtr &operator=(std::nullptr_t)
    {
        clear();
        return *this;
    }

    OwnPtr &operator=(T *) = delete;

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

    bool operator==(std::nullptr_t) const { return m_ptr == nullptr; }
    bool operator==(const T *other) const { return m_ptr == other; }

    template <typename U>
    bool operator==(const OwnPtr<U> &other) const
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
OwnPtr<T> make_own(Args &&...args)
{
    return OwnPtr<T>(new T(std::forward<Args>(args)...));
}

} // namespace he::core
