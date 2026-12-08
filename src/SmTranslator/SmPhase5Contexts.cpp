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

SmExpected<RFuncReturn> SmPhase5Contexts::MakeFuncReturn(SFuncReturn& sFuncRet, RDecl* rDecl, span<RTypeParam*> typeParams, SmTypeResolveScope scope)
{
    SmTypeTranslationContexts contexts{scope, rFactory};
    return Citron::MakeFuncReturn(sFuncRet, rDecl, typeParams, contexts);
}

SmExpected<tuple<vector<RFuncParameter>, bool>> SmPhase5Contexts::MakeFuncParameters(span<SFuncParam> sParams, SmTypeResolveScope scope)
{
    SmTypeTranslationContexts contexts{scope, rFactory};
    return Citron::MakeFuncParameters(sParams, contexts);
}

// struct S<T> { ... }
// impl S : Trait<T> 
SmExpected<RAppliedDecl<RTraitDecl>> SmPhase5Contexts::MakeTrait(STypeExp* sTypeExp, SmDeclContext* declContext, span<RTypeParam*> typeParams)
{
    SmTypeTranslationContexts contexts{SmTypeResolveScope_DeclHeader{declContext, typeParams}, rFactory};

    return TranslateSTypeExpToRTrait(sTypeExp, contexts);
}

} // namespace Citron