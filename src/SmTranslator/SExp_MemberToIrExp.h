#pragma once
#include "SmExpected.h"

namespace Citron {

struct IrExp;
struct SmTranslationContexts;
class SExp_Member;

SmExpected<IrExp*> TranslateSExp_MemberToIrExp(SExp_Member* sExp, SmTranslationContexts& contexts);

} // namespace Citron