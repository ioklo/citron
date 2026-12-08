#pragma once
#include <span>
#include "Syntax/Syntax.h"
#include "RSymbol/RAppliedDecl.h"
#include "SmExpected.h"

namespace Citron {

class STypeExp;
class RDecl;
class RTraitDecl;
class RTypeParam;
class RFactory;
class RFuncReturn;
struct RFuncParameter;
class SmDeclContext;
class SmPhaseManager;
class SmFactory;
class SmTypeResolveScope;

struct SmPhase5Contexts
{
    SmPhaseManager* phaseManager;
    RFactory* rFactory;
    SmFactory* smFactory;
    
public:
    SmExpected<RFuncReturn> MakeFuncReturn(SFuncReturn& funcRet, RDecl* funcDecl, std::span<RTypeParam*> typeParams, SmTypeResolveScope scope);
    SmExpected<std::tuple<std::vector<RFuncParameter>, bool>> MakeFuncParameters(std::span<SFuncParam> sParams, SmTypeResolveScope scope);
    SmExpected<RAppliedDecl<RTraitDecl>> MakeTrait(STypeExp* sTypeExp, SmDeclContext* declContext, std::span<RTypeParam*> typeParams);
};

} // namespace Citron
