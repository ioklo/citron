#pragma once

#include <vector>

#include "Syntax/Syntax.h"
#include "SmExpected.h"

namespace Citron {

struct MStmt;
struct SmTranslationContexts;

SmExpected<void> TranslateSVarDeclToMStmts(std::vector<MStmt*>& outStmts, SVarDecl* varDecl, SmTranslationContexts& contexts);

} // namespace Citron
