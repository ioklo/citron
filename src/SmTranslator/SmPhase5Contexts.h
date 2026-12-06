#pragma once
#include <memory>
#include <expected>
#include <span>
#include "Infra/Ref.h"
#include "Syntax/Syntax.h"
#include "RSymbol/RNames.h"
#include "RSymbol/RAppliedDecl.h"

namespace Citron {

using DiagPtr = std::shared_ptr<struct Diag>;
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
    std::expected<RFuncReturn, DiagPtr> MakeFuncReturn(SFuncReturn& funcRet, RDecl* funcDecl, std::span<RTypeParam*> typeParams, SmTypeResolveScope scope);
    std::expected<std::tuple<std::vector<RFuncParameter>, bool>, DiagPtr> MakeFuncParameters(std::span<SFuncParam> sParams, SmTypeResolveScope scope);
    std::expected<RAppliedDecl<RTraitDecl>, DiagPtr> MakeTrait(STypeExp* sTypeExp, SmDeclContext* declContext, std::span<RTypeParam*> typeParams);
};

} // namespace Citron
