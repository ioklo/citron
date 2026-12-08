#pragma once
#include "SmExpected.h"

namespace Citron {

class SExp_Member;
struct ImExp;
struct SmTranslationContexts;

SmExpected<ImExp*> TranslateSExp_MemberToImExp(SExp_Member* sExp, SmTranslationContexts& contexts);

} // namespace Citron
