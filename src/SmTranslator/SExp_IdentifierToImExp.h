#pragma once
#include "SmExpected.h"

namespace Citron {

struct ImExp;
struct SmTranslationContexts;
class SExp_Identifier;

SmExpected<ImExp*> TranslateSExp_IdentifierToImExp(SExp_Identifier* sExp, SmTranslationContexts& contexts);

} // namespace Citron
