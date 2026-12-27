/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#include "hyper_script/compiler/type.hpp"

#include <hyper_core/assertion.hpp>

namespace he::script {

TypeContext::TypeContext()
{
    m_types = {
        { .kind = TypeKind::Error }, { .kind = TypeKind::Void }, { .kind = TypeKind::Bool }, { .kind = TypeKind::I8 },
        { .kind = TypeKind::I16 },   { .kind = TypeKind::I32 },  { .kind = TypeKind::I64 },  { .kind = TypeKind::U8 },
        { .kind = TypeKind::U16 },   { .kind = TypeKind::U32 },  { .kind = TypeKind::U64 },
    };
}

TypeId TypeContext::create(const Type &type)
{
    const TypeId id = static_cast<TypeId>(m_types.size());
    m_types.emplace_back(type);
    return id;
}

TypeId TypeContext::get_builtin(const TypeKind kind) const
{
    switch (kind) {
    case TypeKind::Error:
        return 0;
    case TypeKind::Void:
        return 1;
    case TypeKind::Bool:
        return 2;
    case TypeKind::I8:
        return 3;
    case TypeKind::I16:
        return 4;
    case TypeKind::I32:
        return 5;
    case TypeKind::I64:
        return 6;
    case TypeKind::U8:
        return 7;
    case TypeKind::U16:
        return 8;
    case TypeKind::U32:
        return 9;
    case TypeKind::U64:
        return 10;
    default:
        break;
    }

    HE_PANIC();
}

const Type &TypeContext::get(const TypeId id) const
{
    HE_ASSERT(id < m_types.size());
    return m_types[id];
}

Type &TypeContext::get_mut(const TypeId id)
{
    HE_ASSERT(id < m_types.size());
    return m_types[id];
}

} // namespace he::script
