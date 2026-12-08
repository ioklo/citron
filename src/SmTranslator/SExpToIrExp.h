#pragma once
#include "SmExpected.h"

namespace Citron {

class SExp;

struct IrExp;
struct SmTranslationContexts;

SmExpected<IrExp*> TranslateSExpToIrExp(SExp* sExp, SmTranslationContexts& contexts);

} // namespace Citron