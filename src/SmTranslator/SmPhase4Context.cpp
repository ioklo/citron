#include "SmPhase4Context.h"
#include "Syntax/Syntax.h"
#include "RSymbol/RTypes.h"
#include "RSymbol/RFactory.h"
#include "RSymbol/RDecl.h"
#include "RSymbol/RTypeParam.h"
#include "CommonTranslation.h"
#include "SmTypeResolveScope.h"
#include "SmTypeTranslationContexts.h"

using namespace std;

namespace Citron {

SmPhase4Context::SmPhase4Context(InRefPtr<RFactory> rFactory)
    : rFactory{rFactory.Share()}
{
}

expected<RFuncReturn, DiagPtr> SmPhase4Context::MakeFuncReturn(SFuncReturn& funcRet, RDecl* decl, std::span<RTypeParam*> typeParams, SmTypeResolveScope scope)
{
    SmTypeTranslationContexts contexts{scope, rFactory.get()};
    return Citron::MakeFuncReturn(funcRet, decl, typeParams, contexts);
}

expected<tuple<vector<RFuncParameter>, bool>, DiagPtr> SmPhase4Context::MakeFuncParameters(span<SFuncParam> sParams, SmTypeResolveScope scope)
{
    SmTypeTranslationContexts contexts{scope, rFactory.get()};
    return Citron::MakeFuncParameters(sParams, contexts);
}

}