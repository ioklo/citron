#pragma once

#include "Syntax/Syntax.h"
#include "ReExp.h"
#include "SmExpected.h"

namespace Citron {

class RType;
struct SmTranslationContexts;

SmExpected<ReExp> TranslateSExpToReExp(SExp* exp, RType* hintType, SmTranslationContexts& contexts);

} // namespace Citron