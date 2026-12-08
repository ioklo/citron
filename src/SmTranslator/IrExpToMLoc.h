#pragma once

#include "SmExpected.h"

namespace Citron {


struct MLoc;

struct IrExp;
struct IrExp_ClassVar;
struct IrExp_SharedStructVar;
struct IrExp_StructVar;
struct SmTranslationContexts;

MLoc* TranslateIrExp_ClassVarToMLoc(IrExp_ClassVar* irExp, SmTranslationContexts& contexts);
MLoc* TranslateIrExp_SharedStructVarToMLoc(IrExp_SharedStructVar* irExp, SmTranslationContexts& contexts);
SmExpected<MLoc*> TranslateIrExp_StructVarToMLoc(IrExp_StructVar* irExp, SmTranslationContexts& contexts);

SmExpected<MLoc*> TranslateIrExpToMLoc(IrExp* irExp, SmTranslationContexts& contexts);

} // namespace 
