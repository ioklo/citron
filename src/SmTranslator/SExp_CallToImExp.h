#pragma once

#include "SmExpected.h"

namespace Citron {

struct ImExp;
struct SmTranslationContexts;
class SExp_Call;

SmExpected<ImExp*> TranslateSExp_CallToImExp(SExp_Call* sExp, SmTranslationContexts& contexts);

} // namespace Citron