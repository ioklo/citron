#pragma once
#include "SmExpected.h"

namespace Citron {

class STypeExp_Member;
class ImTypeExp;
struct SmTypeTranslationContexts;

SmExpected<ImTypeExp> TranslateSTypeExp_MemberToImTypeExp(STypeExp_Member* sTypeExp, SmTypeTranslationContexts& contexts);

} // namespace Citron