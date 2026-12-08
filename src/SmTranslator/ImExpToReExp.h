#pragma once
#include "ReExp.h"
#include "SmExpected.h"

namespace Citron {

struct ImExp;
struct SmTranslationContexts;

SmExpected<ReExp> TranslateImExpToReExp(ImExp* imExp, SmTranslationContexts& contexts);

} // namespace Citron