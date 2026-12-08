#pragma once
#include "SmExpected.h"

namespace Citron {

class SExp;
class RType;
struct ImExp;
struct SmTranslationContexts;

SmExpected<ImExp*> TranslateSExpToImExp(SExp* sExp, RType* hintType, SmTranslationContexts& contexts);

} // namespace Citron