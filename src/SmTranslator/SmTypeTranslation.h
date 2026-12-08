#pragma once
#include <span>
#include "RSymbol/RAppliedDecl.h"
#include "SmExpected.h"

namespace Citron {

class STypeExp;
class RType;
class RTypeArguments;
class RTraitDecl;
class SmTypeRes;

struct SmTypeTranslationContexts;

SmExpected<RType*> TranslateSTypeExpToRType(STypeExp* sTypeExp, SmTypeTranslationContexts& contexts);
SmExpected<RAppliedDecl<RTraitDecl>> TranslateSTypeExpToRTrait(STypeExp* sTypeExp, SmTypeTranslationContexts& contexts);
SmExpected<RType*> MakeType(SmTypeRes& typeRes, std::span<STypeExp*> sMemberTypeArgs, SmTypeTranslationContexts& contexts);
SmExpected<RTypeArguments*> MakeRTypeArguments(std::span<STypeExp*> typeArgs, SmTypeTranslationContexts& contexts);
SmExpected<RTypeArguments*> MakeRTypeArguments(RTypeArguments* outerTypeArgs, std::span<STypeExp*> sMemberTypeArgs, SmTypeTranslationContexts& contexts);


} // namespace Citron
