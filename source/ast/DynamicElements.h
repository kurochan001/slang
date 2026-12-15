//------------------------------------------------------------------------------
// DynamicElements.h
// Internal helper to find references to elements of dynamic objects
//
// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT
//------------------------------------------------------------------------------
#pragma once

#include "slang/ast/ASTVisitor.h"

namespace slang::ast {

/// Finds a reference to an element of a dynamic object in the given expression:
/// an element or a range of a dynamically sized array, or a non-static property
/// of a class object, since class objects are dynamic objects [8.19]. Neither
/// the expression of a type operator [6.23] nor the argument of $typename
/// [20.6.1] may contain one. Returns the expression that makes the reference,
/// or nullptr if there is none.
inline const Expression* findDynamicElement(const Expression& expr) {
    const Expression* found = nullptr;
    auto isDynamicArray = [](const Expression& value) {
        auto& type = value.type->getCanonicalType();
        return type.isUnpackedArray() && !type.hasFixedRange();
    };
    auto isObjectProperty = [](const Symbol& symbol) {
        return symbol.kind == SymbolKind::ClassProperty &&
               symbol.as<ClassPropertySymbol>().lifetime == VariableLifetime::Automatic;
    };

    expr.visit(makeVisitor(
        [&](auto&, const NamedValueExpression& named) {
            // A property named without a handle is accessed through 'this'.
            if (!found && isObjectProperty(named.symbol))
                found = &named;
        },
        [&](auto& v, const ElementSelectExpression& sel) {
            if (!found && isDynamicArray(sel.value()))
                found = &sel;
            else
                v.visitDefault(sel);
        },
        [&](auto& v, const RangeSelectExpression& sel) {
            if (!found && isDynamicArray(sel.value()))
                found = &sel;
            else
                v.visitDefault(sel);
        },
        [&](auto& v, const MemberAccessExpression& access) {
            if (!found && access.value().type->isClass() && isObjectProperty(access.member))
                found = &access;
            else
                v.visitDefault(access);
        }));
    return found;
}

} // namespace slang::ast
