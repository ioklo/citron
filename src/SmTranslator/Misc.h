#pragma once

#include <optional>
#include "Syntax/Syntax.h"
#include "SmExpected.h"

namespace Citron {

class RTypeArguments;
struct MExp;
class RType;
struct SmTranslationContexts;
enum class RFuncParameterKind;


SmExpected<RFuncParameterKind> MakeParamKind(std::optional<SParamModifier> o_modifier, bool bRef);
// TODO: [47] CastMExp의 리턴값 수정, NBC의 암시적 Cast구현하기
// SmExpected<MExp*> CastMExp(MExp* exp, RType* expectedType, SmTranslationContexts& contexts);

bool IsVarType(STypeExp* typeExp);

} // namespace Citron