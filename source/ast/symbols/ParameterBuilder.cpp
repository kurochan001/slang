//------------------------------------------------------------------------------
// ParameterBuilder.cpp
// Helper for constructing parameter symbols
//
// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT
//------------------------------------------------------------------------------
#include "ParameterBuilder.h"

#include "slang/ast/ASTContext.h"
#include "slang/ast/ASTVisitor.h"
#include "slang/ast/Compilation.h"
#include "slang/ast/Scope.h"
#include "slang/ast/symbols/ParameterSymbols.h"
#include "slang/diagnostics/DeclarationsDiags.h"
#include "slang/syntax/AllSyntax.h"

namespace slang::ast {

using namespace syntax;

// Checks the restrictions on the value of a parameter override in a configuration
// [33.4.3]: a hierarchical name has to be the only term of the expression, it can't
// go through a generate block or an array of instances, and the index expressions
// applied to it can only refer to literals and localparams of the configuration.
static void checkConfigParamValue(const Expression& expr, const ASTContext& context) {
    if (expr.bad())
        return;

    // Find the term that remains after stripping implicit conversions and selects.
    SmallVector<const Expression*> indices;
    const Expression* term = &expr;
    while (true) {
        if (term->kind == ExpressionKind::Conversion &&
            term->as<ConversionExpression>().isImplicit()) {
            term = &term->as<ConversionExpression>().operand();
        }
        else if (term->kind == ExpressionKind::ElementSelect) {
            auto& select = term->as<ElementSelectExpression>();
            indices.push_back(&select.selector());
            term = &select.value();
        }
        else if (term->kind == ExpressionKind::RangeSelect) {
            auto& select = term->as<RangeSelectExpression>();
            indices.push_back(&select.left());
            indices.push_back(&select.right());
            term = &select.value();
        }
        else if (term->kind == ExpressionKind::MemberAccess) {
            term = &term->as<MemberAccessExpression>().value();
        }
        else {
            break;
        }
    }

    if (term->kind != ExpressionKind::HierarchicalValue) {
        const Expression* hierRef = nullptr;
        expr.visit(makeVisitor([&](auto&, const HierarchicalValueExpression& e) {
            if (!hierRef)
                hierRef = &e;
        }));

        if (hierRef)
            context.addDiag(diag::ConfigParamHierarchicalTerm, hierRef->sourceRange);
        return;
    }

    for (auto& elem : term->as<HierarchicalValueExpression>().ref.path) {
        auto& sym = *elem.symbol;
        auto parent = sym.getParentScope();
        if (sym.kind == SymbolKind::GenerateBlock || sym.kind == SymbolKind::GenerateBlockArray ||
            sym.kind == SymbolKind::InstanceArray ||
            (parent && parent->asSymbol().kind == SymbolKind::InstanceArray)) {
            context.addDiag(diag::ConfigParamHierarchicalScope, term->sourceRange);
            break;
        }
    }

    for (auto index : indices) {
        bool isConst = true;
        index->visit(makeVisitor(
            [&](auto&, const NamedValueExpression& e) {
                if (e.symbol.kind != SymbolKind::Parameter ||
                    e.symbol.getParentScope() != context.scope) {
                    isConst = false;
                }
            },
            [&](auto&, const HierarchicalValueExpression&) { isConst = false; }));

        if (!isConst)
            context.addDiag(diag::ConfigParamIndexNotConst, index->sourceRange);
    }
}

ParameterBuilder::ParameterBuilder(const Scope& scope, std::string_view definitionName,
                                   std::span<const Decl> parameterDecls) :
    scope(scope), definitionName(definitionName), parameterDecls(parameterDecls) {
}

void ParameterBuilder::setAssignments(const ParameterValueAssignmentSyntax& syntax,
                                      bool isFromConfig) {
    // Special case for config param assignments: if the assignment
    // syntax list is empty, we set all params back to their defaults.
    // This is a config override of each parameter, like #(.P()), so it
    // also takes precedence over defparams [33.4.3].
    if (isFromConfig && syntax.parameters.empty()) {
        assignments.clear();
        for (auto& param : parameterDecls) {
            if (!param.isLocalParam)
                assignments[param.name] = {nullptr, true};
        }
        return;
    }

    // Build up data structures to easily index the parameter assignments. We need to handle
    // both ordered assignment as well as named assignment, though a specific instance can only
    // use one method or the other.
    bool hasParamAssignments = false;
    bool orderedAssignments = true;
    SmallVector<const OrderedParamAssignmentSyntax*> orderedParams;
    SmallMap<std::string_view, std::pair<const NamedParamAssignmentSyntax*, bool>, 8> namedParams;

    for (auto paramBase : syntax.parameters) {
        bool isOrdered = paramBase->kind == SyntaxKind::OrderedParamAssignment;
        if (!hasParamAssignments) {
            hasParamAssignments = true;
            orderedAssignments = isOrdered;
        }
        else if (isOrdered != orderedAssignments) {
            scope.addDiag(diag::MixingOrderedAndNamedParams, paramBase->getFirstToken().location());
            break;
        }

        if (isOrdered)
            orderedParams.push_back(&paramBase->as<OrderedParamAssignmentSyntax>());
        else {
            auto& nas = paramBase->as<NamedParamAssignmentSyntax>();
            auto name = nas.name.valueText();
            if (!name.empty()) {
                auto pair = namedParams.emplace(name, std::make_pair(&nas, false));
                if (!pair.second) {
                    auto& diag = scope.addDiag(diag::DuplicateParamAssignment, nas.name.location());
                    diag << name;
                    diag.addNote(diag::NotePreviousUsage,
                                 pair.first->second.first->name.location());
                }
            }
        }
    }

    // For each parameter assignment we have, match it up to a real parameter
    if (orderedAssignments) {
        uint32_t orderedIndex = 0;
        for (auto& param : parameterDecls) {
            if (orderedIndex >= orderedParams.size())
                break;

            if (param.isLocalParam)
                continue;

            assignments[param.name] = {orderedParams[orderedIndex++]->expr, isFromConfig};
        }

        // Make sure there aren't extra param assignments for non-existent params.
        if (orderedIndex < orderedParams.size()) {
            auto loc = orderedParams[orderedIndex]->getFirstToken().location();
            auto& diag = scope.addDiag(diag::TooManyParamAssignments, loc);
            diag << definitionName;
            diag << orderedParams.size();
            diag << orderedIndex;
        }
    }
    else {
        // Otherwise handle named assignments.
        for (auto& param : parameterDecls) {
            auto it = namedParams.find(param.name);
            if (it == namedParams.end())
                continue;

            auto arg = it->second.first;
            it->second.second = true;
            if (param.isLocalParam) {
                // Can't assign to localparams, so this is an error. If the
                // parameter was declared with 'parameter' it's only local
                // because of the parameter port list, so explain that.
                bool implicitlyLocal = false;
                if (!param.isPortParam && param.hasSyntax) {
                    auto keyword = param.isTypeParam ? param.typeSyntax->keyword
                                                     : param.valueSyntax->keyword;
                    implicitlyLocal = keyword.kind == parsing::TokenKind::ParameterKeyword;
                }

                DiagCode code = implicitlyLocal ? diag::AssignedToLocalBodyParam
                                                : diag::AssignedToLocalPortParam;

                auto& diag = scope.addDiag(code, arg->name.location());
                diag.addNote(diag::NoteDeclarationHere, param.location);
                continue;
            }

            assignments[param.name] = {arg->expr, isFromConfig};
        }

        for (auto& pair : namedParams) {
            // We marked all the args that we used, so anything left over is a param assignment
            // for a non-existent parameter.
            auto [argSyntax, used] = pair.second;
            if (!used) {
                auto& diag = scope.addDiag(diag::ParameterDoesNotExist, argSyntax->name.location());
                diag << argSyntax->name.valueText();
                diag << definitionName;
            }
        }
    }
}

const ParameterSymbolBase& ParameterBuilder::createParam(
    const DefinitionSymbol::ParameterDecl& decl, Scope& newScope, SourceLocation instanceLoc) {

    auto reportError = [&](auto& param) {
        anyErrors = true;
        if (!suppressErrors && !param.name.empty()) {
            auto& diag = scope.addDiag(diag::ParamHasNoValue, instanceLoc);
            diag << definitionName;
            diag << param.name;
        }
    };

    auto& comp = scope.getCompilation();
    const ExpressionSyntax* newInitializer = nullptr;
    bool isFromConfig = false;
    if (auto it = assignments.find(decl.name); it != assignments.end())
        std::tie(newInitializer, isFromConfig) = it->second;

    if (decl.isTypeParam) {
        auto typeRestriction = ForwardTypeRestriction::None;
        if (decl.hasSyntax && decl.typeSyntax && decl.typeSyntax->typeRestriction)
            typeRestriction = SemanticFacts::getTypeRestriction(*decl.typeSyntax->typeRestriction);

        auto param = comp.emplace<TypeParameterSymbol>(newScope, decl.name, decl.location,
                                                       decl.isLocalParam, decl.isPortParam,
                                                       typeRestriction);
        param->setAttributes(scope, decl.attributes);

        if (decl.hasSyntax) {
            if (decl.typeDecl) {
                newScope.addEnumMembers(*decl.typeDecl);
                param->setTypeSyntax(*decl.typeDecl);
                if (decl.typeDecl->assignment)
                    param->defaultValSyntax = decl.typeDecl->assignment->type;
            }
        }

        auto& tt = param->targetType;
        if (newInitializer) {
            // If this is a NameSyntax, the parser didn't know we were assigning to
            // a type parameter, so fix it up into a NamedTypeSyntax to get a type from it.
            tt.addFlags(DeclaredTypeFlags::TypeOverridden);
            if (NameSyntax::isKind(newInitializer->kind)) {
                auto nameSyntax = deepClone(newInitializer->as<NameSyntax>(), comp);
                auto namedType = comp.emplace<NamedTypeSyntax>(*nameSyntax);

                tt.setTypeSyntax(*namedType);
            }
            else if (!DataTypeSyntax::isKind(newInitializer->kind)) {
                tt.setType(comp.getErrorType());
                scope.addDiag(diag::BadTypeParamExpr, newInitializer->getFirstToken().location())
                    << param->name;
            }
            else {
                tt.setTypeSyntax(newInitializer->as<DataTypeSyntax>());
            }
        }
        else if (!decl.hasSyntax) {
            if (decl.givenType)
                tt.setType(*decl.givenType);
            else
                tt.setType(comp.getErrorType());
        }
        else {
            SLANG_ASSERT(decl.typeDecl);
            param->setSyntax(*decl.typeDecl);
            if (decl.typeDecl->assignment)
                tt.setTypeSyntax(*decl.typeDecl->assignment->type);
            else
                tt.setType(comp.getErrorType());
        }

        newScope.addMember(*param);

        if (!param->isLocalParam()) {
            if (forceInvalidValues) {
                tt.setType(comp.getErrorType());
            }
            else if (newInitializer) {
                if (isFromConfig) {
                    SLANG_ASSERT(configScope);
                    tt.forceResolveAt(
                        ASTContext(*configScope, LookupLocation::max, ASTFlags::ConfigParam));
                }
                else if (instanceContext) {
                    tt.forceResolveAt(*instanceContext);
                }
            }
            else if (param->isPortParam() && !tt.getTypeSyntax() &&
                     (decl.hasSyntax || !decl.givenType)) {
                reportError(*param);
            }
        }

        return *param;
    }
    else {
        auto param = comp.emplace<ParameterSymbol>(decl.name, decl.location, decl.isLocalParam,
                                                   decl.isPortParam);
        param->setAttributes(scope, decl.attributes);

        if (decl.hasSyntax) {
            param->defaultValSyntax = decl.valueDecl;
            newScope.addEnumMembers(*decl.valueDecl);
            if (decl.valueDecl == *decl.valueSyntax->declarators.begin())
                newScope.addEnumMembers(*decl.valueSyntax->type);
        }

        auto& declType = *param->getDeclaredType();
        if (newInitializer)
            declType.addFlags(DeclaredTypeFlags::InitializerOverridden);

        if (!decl.hasSyntax) {
            SLANG_ASSERT(decl.givenType);
            param->setType(*decl.givenType);
            if (decl.givenInitializer)
                param->setInitializer(*decl.givenInitializer);
        }
        else {
            SLANG_ASSERT(decl.valueSyntax);
            SLANG_ASSERT(decl.valueDecl);

            param->setDeclaredType(*decl.valueSyntax->type);
            param->setFromDeclarator(*decl.valueDecl);
        }

        if (newInitializer) {
            param->setInitializerSyntax(*newInitializer,
                                        newInitializer->getFirstToken().location());
        }

        newScope.addMember(*param);

        // If there is an override node, see if this parameter is in it.
        // Note that we ignore the override node if this is from a configuration,
        // as the LRM says config overrides take precedence over defparams.
        if (auto paramSyntax = param->getSyntax(); overrideNode && paramSyntax && !isFromConfig) {
            if (auto it = overrideNode->paramOverrides.find(paramSyntax);
                it != overrideNode->paramOverrides.end()) {

                // If there is an expression tree here use that as the initializer syntax.
                // Otherwise we expect the value to override is already evaluated.
                if (!it->second.expr) {
                    if (it->second.defparam)
                        param->setDefParamValue(comp, it->second.cv, it->second.isImplicitString);
                    else
                        param->setValue(comp, it->second.cv, /* needsCoercion */ true);
                    return *param;
                }

                // Fall through to the logic below that will evaluate the initializer.
                newInitializer = it->second.expr;
                param->setInitializerSyntax(*newInitializer,
                                            newInitializer->getFirstToken().location());
            }
        }

        if (!param->isLocalParam()) {
            if (forceInvalidValues) {
                param->setValue(comp, nullptr, /* needsCoercion */ false);
            }
            else if (newInitializer) {
                if (isFromConfig) {
                    SLANG_ASSERT(configScope);
                    param->setIsFromConfig(true);

                    ASTContext context(*configScope, LookupLocation::max, ASTFlags::ConfigParam);
                    declType.resolveAt(context);
                    if (auto init = declType.getInitializer())
                        checkConfigParamValue(*init, context);
                }
                else if (instanceContext) {
                    declType.resolveAt(*instanceContext);
                }
            }
            else if (param->isPortParam() && !declType.getInitializerSyntax()) {
                reportError(*param);
            }
        }

        return *param;
    }
}

void ParameterBuilder::createDecls(const Scope& scope, const ParameterDeclarationBaseSyntax& syntax,
                                   bool isLocal, bool isPort,
                                   std::span<const AttributeInstanceSyntax* const> attributes,
                                   SmallVectorBase<Decl>& results) {
    if (syntax.kind == SyntaxKind::ParameterDeclaration) {
        auto& paramSyntax = syntax.as<ParameterDeclarationSyntax>();
        for (auto decl : paramSyntax.declarators)
            results.emplace_back(scope, paramSyntax, *decl, isLocal, isPort, attributes);
    }
    else {
        auto& paramSyntax = syntax.as<TypeParameterDeclarationSyntax>();
        for (auto decl : paramSyntax.declarators)
            results.emplace_back(scope, paramSyntax, *decl, isLocal, isPort, attributes);
    }
}

void ParameterBuilder::createDecls(const Scope& scope, const ParameterPortListSyntax& syntax,
                                   SmallVectorBase<Decl>& results) {
    bool lastLocal = false;
    for (auto declaration : syntax.declarations) {
        // It's legal to leave off the parameter keyword in the parameter port list.
        // If you do so, we "inherit" the parameter or localparam keyword from the
        // previous entry.
        if (declaration->keyword) {
            lastLocal = declaration->keyword.kind == parsing::TokenKind::LocalParamKeyword;
        }

        createDecls(scope, *declaration, lastLocal, /* isPort */ true, {}, results);
    }
}

} // namespace slang::ast
