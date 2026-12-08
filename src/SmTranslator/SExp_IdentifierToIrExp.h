#pragma once
#include "SmExpected.h"

namespace Citron {

class RTypeArguments;
struct ImExp;
struct IrExp;
struct SmTranslationContexts;
class SExp_Identifier;

SmExpected<IrExp*> TranslateSExp_IdentifierToIrExp(SExp_Identifier* sExp, SmTranslationContexts& contexts);

} // namespace Citron