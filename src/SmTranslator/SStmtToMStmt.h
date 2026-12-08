#pragma once

#include <optional>
#include <span>

#include "Syntax/Syntax.h"
#include "SmExpected.h"

namespace Citron {

struct MStmt;
struct MStmt_Scope;
struct SmTranslationContexts;

SmExpected<void> TranslateSStmtsToMStmts(std::vector<MStmt*>& outStmts, std::span<SStmt*> stmts, SmTranslationContexts& contexts);
SmExpected<MStmt_Scope*> TranslateScopedSStmtsToMStmt_Scope(std::span<SStmt*> stmts, SmTranslationContexts& contexts);

} // namespace Citron