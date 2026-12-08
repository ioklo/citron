#include "SmTranslator.h"

#include "Infra/Ptr.h"
#include "Infra/Expected.h"

#include "RSymbol/RModule.h"
#include "RSymbol/RFactory.h"
#include "MIR/MFactory.h"
#include "MIR/MFuncBody.h"

#include "SmFactory.h"
#include "SmScriptTranslation.h"
#include "SmPhaseManager.h"
#include "BinOpQueryService.h"

using namespace std;
using namespace Citron;

namespace Citron {

SmExpected<SmTranslationResult> TranslateSyntax(
    string moduleName,
    span<SScript*> scripts, // translation units
    span<EModule*> referenceModules,
    InRefPtr<Logger> logger,
    InRefPtr<RFactory> rFactory,
    InRefPtr<MFactory> mFactory)
{
    // TODO: NewRootNamespaceDecl이 아니라 RootNamespaceGroupDecl이어야 할것 같고, 모듈은 rootNamespaceDeclGroup을 가져야 할 것 같다

    // 모듈은 모든 translation unit에 대해 하나만 갖는다. symbol tree도 하나고, namespace도 하나다
    auto* rModule = rFactory->MakeModule(std::move(moduleName));
    auto* rRootNamespace = rFactory->MakeRootNamespaceDecl(rModule, rFactory);
    rModule->InitRootNamespace(rRootNamespace);

    auto smFactory = MakePtr<SmFactory>();
    auto binOpQueryService = MakePtr<BinOpQueryService>(*rFactory);
    
    SmPhaseManager phaseManager{logger, rFactory, mFactory, smFactory, binOpQueryService};

    // translation units
    for (auto* script : scripts)
    {
        auto e_result = SmTranslateScript(script, rModule, rFactory, phaseManager);
        RETURN_ON_ERROR(e_result);
    }

    auto e_funcBodies = phaseManager.Run();
    RETURN_ON_ERROR(e_funcBodies);

    auto* mData = mFactory->MakeMData(move(*e_funcBodies));
    return SmTranslationResult{rModule, mData};
}

} // namespace Citron
