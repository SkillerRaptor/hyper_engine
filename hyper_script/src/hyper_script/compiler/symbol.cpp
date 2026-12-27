/*
 * Copyright (c) 2026-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#include "hyper_script/compiler/symbol.hpp"

#include <hyper_core/assertion.hpp>

namespace he::script {

SymbolId SymbolTable::create(const Symbol &symbol)
{
    const SymbolId id = static_cast<SymbolId>(m_symbols.size());
    m_symbols.emplace_back(symbol);
    return id;
}

const Symbol &SymbolTable::get(const SymbolId id) const
{
    HE_ASSERT(id < m_symbols.size());
    return m_symbols[id];
}

Symbol &SymbolTable::get_mut(const SymbolId id)
{
    HE_ASSERT(id < m_symbols.size());
    return m_symbols[id];
}

} // namespace he::script
