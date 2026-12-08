#pragma once
#include "SmExpected.h"

namespace Citron {

class STypeExp;
class ImTypeExp;
struct SmTypeTranslationContexts;

SmExpected<ImTypeExp> TranslateSTypeExpToImTypeExp(STypeExp* sTypeExp, SmTypeTranslationContexts& contexts);


} // namespace Citron
