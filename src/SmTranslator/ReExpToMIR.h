#pragma once
#include "MIR/MCreate.h"
#include "MIR/MRead.h"
#include "ReExp.h"
#include "SmExpected.h"

namespace Citron {

class IDesignatedDiagnostic;
struct SmTranslationContexts;

SmExpected<MCreate> TranslateReExpToMCreate(ReExp& reExp, SmTranslationContexts& contexts);
SmExpected<MRead> TranslateReExpToMRead(ReExp& reExp, SmTranslationContexts& contexts);
SmExpected<MLoc*> TranslateReExpToMLoc(ReExp& reExp, bool bMaterializeExp, IDesignatedDiagnostic* notLocationDiag, SmTranslationContexts& contexts);

} // namespace Citron
