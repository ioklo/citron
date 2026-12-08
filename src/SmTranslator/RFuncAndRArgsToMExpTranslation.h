#pragma once

#include <vector>

#include "MIR/MArgument.h"
#include "RSymbol/RFuncDecl.h"
#include "SmExpected.h"

namespace Citron {

class RTypeArguments;
struct MStmt;
struct MLoc;
struct SmTranslationContexts;

SmExpected<MStmt*> TranslateRFuncAndNArgsToMStmt(RFuncDecl* decl, RTypeArguments* typeArgs, MLoc* instance, std::vector<MArgument>&& args, SmTranslationContexts& contexts);

} // namespace Citron