#include "SmPhase5Contexts.h"
#include "Syntax/Syntax.h"
#include "RSymbol/RDecl.h"
#include "RSymbol/RFuncReturn.h"
#include "RSymbol/RFuncParameter.h"
#include "CommonTranslation.h"
#include "SmDeclContext.h"
#include "SmTypeTranslation.h"
#include "SmTypeTranslationContexts.h"

using namespace std;

namespace Citron {

expected<RFuncReturn, DiagPtr> SmPhase5Contexts::MakeFuncReturn(SFuncReturn& sFuncRet, RDecl* rDecl, span<RTypeParam*> typeParams, SmTypeResolveScope scope)
{
    SmTypeTranslationContexts contexts{scope, rFactory};
    return Citron::MakeFuncReturn(sFuncRet, rDecl, typeParams, contexts);
}

expected<tuple<vector<RFuncParameter>, bool>, DiagPtr> SmPhase5Contexts::MakeFuncParameters(span<SFuncParam> sParams, SmTypeResolveScope scope)
{
    SmTypeTranslationContexts contexts{scope, rFactory};
    return Citron::MakeFuncParameters(sParams, contexts);
}

// struct S<T> { ... }
// impl S : Trait<T> 
expected<RAppliedDecl<RTraitDecl>, DiagPtr> SmPhase5Contexts::MakeTrait(STypeExp* sTypeExp, SmDeclContext* declContext, span<RTypeParam*> typeParams)
{
    SmTypeTranslationContexts contexts{SmTypeResolveScope_DeclHeader{declContext, typeParams}, rFactory};

    return TranslateSTypeExpToRTrait(sTypeExp, contexts);
}

} // namespace Citron