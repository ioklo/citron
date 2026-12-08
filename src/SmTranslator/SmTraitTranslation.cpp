#include "SmTraitTranslation.h"
#include "Infra/Ptr.h"
#include "Infra/Expected.h"
#include "Syntax/Syntax.h"
#include "RSymbol/RTypeDeclOuter.h"
#include "RSymbol/RNames.h"
#include "RSymbol/RDeclKey.h"
#include "RSymbol/RTraitDecl.h"
#include "RSymbol/RFactory.h"
#include "CommonTranslation.h"
#include "SmDeclContext_Decl.h"
#include "SmTraitTypeTranslation.h"
#include "SmTraitFuncTranslation.h"

using namespace std;

namespace Citron {

SmExpected<void> SmTranslateTrait(InRefPtr<SmDeclContext> outerDeclContext, RTypeDeclOuter outer, STraitDecl* sTrait, InRefPtr<RFactory> rFactory, SmPhaseManager& phaseManager)
{
    RName traitName{RName::Normal(sTrait->name)};
    auto* rTraitDecl = rFactory->MakeDecl<RTraitDecl>(RDeclKey::Normal(traitName), outer, move(traitName), rFactory);

    auto typeParams = MakeTypeParams(outer.GetDecl()->GetAllTypeParamCount(), rTraitDecl, sTrait->typeParams, rFactory);
    rTraitDecl->InitTypeParams(move(typeParams));
    outer.AddType(rTraitDecl);

    SmDeclContextPtr traitDeclContext = MakePtr<SmDeclContext_Decl<RTraitDecl>>(outerDeclContext, rTraitDecl, rTraitDecl->MakeOpenTypeArgs(*rFactory));

    for (auto& sMemberDecl : sTrait->memberDecls)
    {
        auto e_result = visit([&traitDeclContext, rTraitDecl, &rFactory, &phaseManager](auto* sMemberDecl) -> SmExpected<void> {
            using T = remove_cvref_t<decltype(sMemberDecl)>;

            if constexpr (same_as<T, STraitTypeDecl*>)
            {
                auto e_result = SmTranslateTraitType(traitDeclContext, sMemberDecl, rTraitDecl, rFactory, phaseManager);
                RETURN_ON_ERROR(e_result);
                return {};
            }
            else if constexpr (same_as<T, STraitFuncDecl*>)
            {
                auto e_result = SmTranslateTraitFunc(traitDeclContext, rTraitDecl, sMemberDecl, rFactory, phaseManager);
                RETURN_ON_ERROR(e_result);
                return {};
            }
            else static_assert(false);

        }, sMemberDecl);

        RETURN_ON_ERROR(e_result);
    }

    return {};
}

} // namespace Citron