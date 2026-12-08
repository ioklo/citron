#pragma once

#include "SmExpected.h"

namespace Citron {

struct MSharedExp;

struct IrExp;
struct IrExp_ClassVar;
struct IrExp_SharedStructVar;
struct IrExp_StructVar;
struct SmTranslationContexts;

SmExpected<MSharedExp*> TranslateIrExpToMSharedExp(IrExp* irExp, SmTranslationContexts& contexts);

} // namespace 