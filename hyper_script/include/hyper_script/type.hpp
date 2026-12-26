/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <limits>
#include <optional>
#include <vector>

#include <hyper_core/types.hpp>

namespace he::script {

using TypeId = u32;
static constexpr TypeId s_invalid_type_id = std::numeric_limits<TypeId>::max();

enum class TypeKind : u8 {
    Error = 0,
    Void,
    Bool,
    I8,
    I16,
    I32,
    I64,
    U8,
    U16,
    U32,
    U64,
    Function,
};

struct FunctionType {
    std::vector<TypeId> parameter_types;
    TypeId return_type = s_invalid_type_id;
};

struct Type {
    TypeKind kind;
    std::optional<FunctionType> function_type;
};

class TypeContext {
public:
    TypeContext();

    TypeId create(const Type &);
    TypeId get_builtin(TypeKind) const;

    const Type &get(TypeId) const;
    Type &get_mut(TypeId);

    TypeId error_type() const { return get_builtin(TypeKind::Error); }

private:
    std::vector<Type> m_types;
};

} // namespace he::script
