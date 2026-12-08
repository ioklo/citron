#include "SmEnumElemTranslation.h"
#include "Infra/Ptr.h"
#include "Infra/Expected.h"
#include "Syntax/Syntax.h"
#include "RSymbol/RNames.h"
#include "RSymbol/RFactory.h"
#include "RSymbol/RDeclKey.h"
#include "RSymbol/REnumDecl.h"
#include "RSymbol/REnumElemDecl.h"
#include "SmDeclContext_Decl.h"
#include "SmEnumElemVarTranslation.h"

using namespace std;

namespace Citron {

SmExpected<void> SmTranslateEnumElem(SEnumElemDecl* sEnumElem, REnumDecl* rEnum, InRefPtr<SmDeclContext> outerContext, InRefPtr<RFactory> rFactory, SmPhaseManager& phaseManager)
{
    RName elemName{RName::Normal(sEnumElem->name)};
    auto* rEnumElem = rFactory->MakeDecl<REnumElemDecl>(RDeclKey::Normal(elemName), rEnum, move(elemName), rFactory);
    rEnum->AddElem(rEnumElem);

    auto* emptyTypeArgs = rFactory->MakeEmptyTypeArguments();
    SmDeclContextPtr enumElemDeclContext = MakePtr<SmDeclContext_Decl<REnumElemDecl>>(outerContext, rEnumElem, emptyTypeArgs);

    // EnumElemVar
    for (auto* sEnumElemVar : sEnumElem->vars)
    {
        auto e_result = SmTranslateEnumElemVar(enumElemDeclContext, sEnumElemVar, rEnumElem, rFactory, phaseManager);
        RETURN_ON_ERROR(e_result);
    }

    return {};
}

} // namespace Citron