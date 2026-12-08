#pragma once
#include "SmExpected.h"

namespace Citron {

class STypeExp_Id;
class ImTypeExp;
struct SmTypeTranslationContexts;

SmExpected<ImTypeExp> TranslateSTypeExp_IdToImTypeExp(STypeExp_Id* sTypeExp, SmTypeTranslationContexts& contexts);

} // namespace Citron
