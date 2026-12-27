/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <limits>
#include <vector>

#include <hyper_core/types.hpp>

#include "hyper_script/compiler/ast.hpp"
#include "hyper_script/compiler/type.hpp"

namespace he::script {

using SymbolId = u32;
static constexpr SymbolId s_invalid_symbol_id = std::numeric_limits<SymbolId>::max();

enum class SymbolKind : u8 {
    Function = 0,
    Parameter,
    Variable,
};

struct Symbol {
    ast::Identifier identifier;
    SymbolKind kind;
    TypeId type = s_invalid_type_id;
};

class SymbolTable {
public:
    SymbolId create(const Symbol &);

    const Symbol &get(SymbolId) const;
    Symbol &get_mut(SymbolId);

private:
    std::vector<Symbol> m_symbols;
};

} // namespace he::script
