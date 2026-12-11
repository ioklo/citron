#include "SmGlobalFuncTranslation.h"

#include "Infra/Expected.h"
#include "Infra/Ptr.h"
#include "Infra/RefPtr.h"
#include "Syntax/Syntax.h"
#include "RSymbol/RGlobalFuncDecl.h"
#include "RSymbol/RNamespace.h"
#include "RSymbol/RFactory.h"

#include "MIR/MFuncBody.h"

#include "CommonTranslation.h"
#include "SmPhaseManager.h"
#include "SmPhase4Context.h"
#include "SmPhase7Context.h"
#include "SmDeclContext_Decl.h"
#include "SmTypeResolveScope.h"
#include "ISmPhaseTask.h"
#include "ISmPhase4Task.h"
#include "ISmPhase7Task.h"

using namespace std;

namespace Citron {
namespace {

class SmGlobalFuncTask
    : public ISmPhaseTask
    , public ISmPhase4Task
    , public ISmPhase7Task
{
    SmDeclContextPtr outerDeclContext;
    SGlobalFuncDecl* syntax;
    RNamespace* rOuter;
    RGlobalFuncDecl* rFuncDecl;
    RFactoryPtr rFactory;

public:
    SmGlobalFuncTask(InRefPtr<SmDeclContext> outerDeclContext, SGlobalFuncDecl* syntax, RNamespace* rOuter, RGlobalFuncDecl* rFuncDecl, InRefPtr<RFactory> rFactory)
        : outerDeclContext{outerDeclContext.Share()}, syntax{syntax}, rOuter{rOuter}, rFuncDecl{rFuncDecl}, rFactory{rFactory.Share()}
    {
    }

    RDecl* ISmPhase4Task_GetDecl() final;
    SmExpected<void> RunPhase4(SmPhase4Context& context) final;
    SmExpected<MFuncBody> RunPhase7(SmPhase7Context& context) final;
};

} // namespace
} // namespace Citron

namespace Citron {

SmExpected<void> SmTranslateGlobalFunc(InRefPtr<SmDeclContext> outerDeclContext, SGlobalFuncDecl* sGlobalFuncDecl, RNamespace* rOuter, InRefPtr<RFactory> rFactory, SmPhaseManager& phaseManager)
{
    auto accessor = MakeNamespaceMemberAccessor(sGlobalFuncDecl->accessModifier);

    bool bSeqFunc = false; // TODO:
    auto* rFuncDecl = MakeRDeclWithTypeParams<RGlobalFuncDecl>(rOuter->GetAllTypeParamCount(), sGlobalFuncDecl->typeParams, rFactory,
        rOuter, accessor, RName::Normal(sGlobalFuncDecl->name), bSeqFunc);

    phaseManager.AddTask<SmGlobalFuncTask>(outerDeclContext, sGlobalFuncDecl, rOuter, rFuncDecl, rFactory);
    return {};
}

namespace {

RDecl* SmGlobalFuncTask::ISmPhase4Task_GetDecl()
{
    return rFuncDecl;
}

SmExpected<void> SmGlobalFuncTask::RunPhase4(SmPhase4Context& context)
{   
    auto typeParams = rFuncDecl->GetTypeParams();

    SmTypeResolveScope_DeclHeader scope{outerDeclContext.get(), typeParams};
    auto e_funcRet = context.MakeFuncReturn(syntax->funcRet, rFuncDecl, typeParams, scope);
    RETURN_ON_ERROR(e_funcRet);

    auto e_parametersInfo = context.MakeFuncParameters(syntax->parameters, scope);
    RETURN_ON_ERROR_REFDECL(e_parametersInfo, [rParameters, bLastParamVariadic]);

    rFuncDecl->Init(RDeclKey::Func(RName::Normal(syntax->name), rParameters), move(*e_funcRet), move(rParameters), bLastParamVariadic);
    rOuter->AddGlobalFuncDecl(rFuncDecl);

    return {};
}

SmExpected<MFuncBody> SmGlobalFuncTask::RunPhase7(SmPhase7Context& context)
{
    // rFuncDecl에 대한 SmDeclContext를 만든다
    SmDeclContextPtr declContext = MakePtr<SmDeclContext_Decl<RGlobalFuncDecl>>(outerDeclContext, rFuncDecl, rFuncDecl->MakeOpenTypeArgs(*rFactory));
    return context.Translate(move(declContext), rFuncDecl, syntax->bSequence, syntax->body);
}

} // namespace
} // namespace Citron