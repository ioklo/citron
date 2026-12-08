#include "SmEnumTranslation.h"
#include "Infra/Ptr.h"
#include "Infra/Expected.h"
#include "Syntax/Syntax.h"
#include "RSymbol/RNames.h"
#include "RSymbol/RTypeDeclOuter.h"
#include "RSymbol/REnumDecl.h"
#include "RSymbol/RDeclKey.h"
#include "RSymbol/RFactory.h"
#include "CommonTranslation.h"
#include "SmDeclContext_Decl.h"
#include "SmEnumElemTranslation.h"

using namespace std;

namespace Citron {

// body를 만들지 않으므로 declContext를 만들지 않는다
SmExpected<void> SmTranslateEnum(InRefPtr<SmDeclContext> outerDeclContext, RTypeDeclOuter outer, SEnumDecl* sEnum, InRefPtr<RFactory> rFactory, SmPhaseManager& phaseManager)
{
    RName enumName{RName::Normal(sEnum->name)};

    auto* rEnum = MakeRDeclWithTypeParams<REnumDecl>(
        outer.GetDecl()->GetAllTypeParamCount(), sEnum->typeParams, rFactory, 
        RDeclKey::Normal(enumName), outer, move(enumName), rFactory);
    outer.AddType(rEnum);

    SmDeclContextPtr enumDeclContext = MakePtr<SmDeclContext_Decl<REnumDecl>>(outerDeclContext, rEnum, rEnum->MakeOpenTypeArgs(*rFactory));

    // EnumElem
    for (auto* sEnumElem : sEnum->elements)
    {
        auto e_result = SmTranslateEnumElem(sEnumElem, rEnum, enumDeclContext, rFactory, phaseManager);
        RETURN_ON_ERROR(e_result);
    }

    return {};
}



} // namespace Citron