#include "SmImplTraitFuncTranslation.h"
#include "Infra/Ptr.h"
#include "Infra/Expected.h"
#include "Syntax/Syntax.h"
#include "RSymbol/RImplTraitDecl.h"
#include "RSymbol/RImplTraitFuncDecl.h"
#include "RSymbol/RImplTraitMemberDecl.h"
#include "RSymbol/RFactory.h"
#include "MIR/MFuncBody.h"
#include "SmDeclContext_Decl.h"
#include "SmPhase5Contexts.h"
#include "SmPhase7Context.h"
#include "SmPhaseManager.h"
#include "CommonTranslation.h"
#include "ISmPhaseTask.h"
#include "ISmPhase5Task.h"
#include "ISmPhase7Task.h"
#include "SmTypeResolveScope.h"
#include "SmTypeTranslationContexts.h"

using namespace std;

namespace Citron {
namespace {

class SmImplTraitFuncTask
    : public ISmPhaseTask
    , public ISmPhase5Task
    , public ISmPhase7Task
{
    SmDeclContextPtr outerDeclContext;
    RImplTraitDecl* rImplTraitDecl;
    RImplTraitFuncDecl* rImplTraitFuncDecl;
    SImplTraitFuncDecl* sImplTraitFuncDecl;
    RFactoryPtr rFactory;

public:
    SmImplTraitFuncTask(InRefPtr<SmDeclContext> outerDeclContext, RImplTraitDecl* rImplTraitDecl, RImplTraitFuncDecl* rImplTraitFuncDecl, SImplTraitFuncDecl* sImplTraitFuncDecl, InRefPtr<RFactory> rFactory);

    SmExpected<void> RunPhase5(SmPhase5Contexts& contexts) final;
    SmExpected<MFuncBody> RunPhase7(SmPhase7Context& context) final;
};

} // namespace
} // namespace Citron

namespace Citron {

SmExpected<void> SmTranslateImplTraitFunc(InRefPtr<SmDeclContext> outerDeclContext, SImplTraitFuncDecl* sImplTraitFuncDecl, RImplTraitDecl* rImplTraitDecl, InRefPtr<RFactory> rFactory, SmPhaseManager& phaseManager)
{
    // RImplTraitFuncDecl를 만든다
    auto* rImplTraitFuncDecl = MakeRDeclWithTypeParams<RImplTraitFuncDecl>(rImplTraitDecl->GetAllTypeParamCount(), sImplTraitFuncDecl->typeParams, rFactory,
        rImplTraitDecl, /*bSeqFunc*/sImplTraitFuncDecl->bSequence, RName::Normal(sImplTraitFuncDecl->name));

    phaseManager.AddTask<SmImplTraitFuncTask>(outerDeclContext, rImplTraitDecl, rImplTraitFuncDecl, sImplTraitFuncDecl, rFactory);
    return {};
}

namespace {

SmImplTraitFuncTask::SmImplTraitFuncTask(InRefPtr<SmDeclContext> outerDeclContext, RImplTraitDecl* rImplTraitDecl, RImplTraitFuncDecl* rImplTraitFuncDecl, SImplTraitFuncDecl* sImplTraitFuncDecl, InRefPtr<RFactory> rFactory)
    : outerDeclContext{outerDeclContext.Share()}, rImplTraitDecl{rImplTraitDecl}, rImplTraitFuncDecl{rImplTraitFuncDecl}, sImplTraitFuncDecl{sImplTraitFuncDecl}, rFactory{rFactory.Share()}
{
}

SmExpected<void> SmImplTraitFuncTask::RunPhase5(SmPhase5Contexts& contexts)
{
    // rImplTraitDecl->GetTarget 때문에 ImplTraitDecl이 
    contexts.EnsurePhase5Completion(rImplTraitDecl);

    auto typeParams = rImplTraitFuncDecl->GetTypeParams();

    SmTypeResolveScope_DeclHeader typeResolveScope{outerDeclContext.get(), typeParams};
    auto e_funcRet = contexts.MakeFuncReturn(sImplTraitFuncDecl->funcReturn, rImplTraitFuncDecl, typeParams, typeResolveScope);
    RETURN_ON_ERROR(e_funcRet);

    auto e_funcInfo = contexts.MakeFuncParameters(sImplTraitFuncDecl->parameters, typeResolveScope);
    RETURN_ON_ERROR_REFDECL(e_funcInfo, [funcParams, bLastParamVariadic]);

    auto key = RDeclKey::Func(RName::Normal(sImplTraitFuncDecl->name), funcParams);
    RThisKind thisKind{RThisKind_Ref{rFactory->MakeStructType(rImplTraitDecl->GetTarget())}};

    rImplTraitFuncDecl->Init(move(key), move(*e_funcRet), move(thisKind), move(funcParams), bLastParamVariadic);
    rImplTraitDecl->AddMember(rImplTraitFuncDecl);

    return {};
}

SmExpected<MFuncBody> SmImplTraitFuncTask::RunPhase7(SmPhase7Context& context)
{
    SmDeclContextPtr declContext = MakePtr<SmDeclContext_Decl<RImplTraitFuncDecl>>(outerDeclContext, rImplTraitFuncDecl, rImplTraitFuncDecl->MakeOpenTypeArgs(*rFactory));
    return context.Translate(move(declContext), rImplTraitFuncDecl, sImplTraitFuncDecl->bSequence, sImplTraitFuncDecl->body);
}

} // namespace
} // namespace Citron