#include "SmStructFuncTranslation.h"

#include "Infra/Expected.h"
#include "Infra/Ptr.h"
#include "RSymbol/RStructDecl.h"
#include "RSymbol/RStructFuncDecl.h"
#include "RSymbol/RFactory.h"

#include "MIR/MFuncBody.h"

#include "SmPhase4Context.h"
#include "SmPhase7Context.h"
#include "CommonTranslation.h"
#include "SmPhaseManager.h"
#include "SmDeclContext_Decl.h"
#include "SmTypeTranslation.h"
#include "SmTypeResolveScope.h"
#include "ISmPhaseTask.h"
#include "ISmPhase4Task.h"
#include "ISmPhase7Task.h"

using namespace std;

namespace Citron {
namespace {

class StructFuncTask
    : public ISmPhaseTask
    , public ISmPhase4Task
    , public ISmPhase7Task
{
    SmDeclContextPtr structDeclContext;
    RStructFuncDecl* rStructFunc;
    SStructFuncDecl* sStructFunc;
    RFactoryPtr rFactory;

public:
    StructFuncTask(InRefPtr<SmDeclContext> structDeclContext, RStructFuncDecl* rStructFunc, SStructFuncDecl* sStructFunc, InRefPtr<RFactory> rFactory)
        : structDeclContext{structDeclContext.Share()}, rStructFunc{rStructFunc}, sStructFunc{sStructFunc}, rFactory{rFactory.Share()}
    {
    }

    RDecl* ISmPhase4Task_GetDecl() final;
    SmExpected<void> RunPhase4(SmPhase4Context& context) final;
    SmExpected<MFuncBody> RunPhase7(SmPhase7Context& context) final;
};

} // namespace
} // namespace Citron

namespace Citron {

SmExpected<void> SmTranslateStructFunc(InRefPtr<SmDeclContext> structDeclContext, RStructDecl* rStructDecl, SStructFuncDecl* sStructFuncDecl, InRefPtr<RFactory> rFactory, SmPhaseManager& phaseManager)
{
    auto accessor = MakeStructMemberAccessor(sStructFuncDecl->accessModifier);

    auto* rStructFuncDecl = MakeRDeclWithTypeParams<RStructFuncDecl>(rStructDecl->GetAllTypeParamCount(), sStructFuncDecl->typeParams, rFactory,
        rStructDecl, accessor, RName::Normal(sStructFuncDecl->name), sStructFuncDecl->bSequence);

    phaseManager.AddTask<StructFuncTask>(structDeclContext, rStructFuncDecl, sStructFuncDecl, rFactory);
    return {};
}

namespace {

RDecl* StructFuncTask::ISmPhase4Task_GetDecl()
{
    return rStructFunc;
}

SmExpected<void> StructFuncTask::RunPhase4(SmPhase4Context& context)
{
    auto* rStruct = rStructFunc->GetStruct();
    auto typeParams = rStructFunc->GetTypeParams();

    // 만들어진 typeParam도 검색대상이다
    SmTypeResolveScope_DeclHeader scope{structDeclContext.get(), typeParams};
    auto e_funcRet = context.MakeFuncReturn(sStructFunc->funcRet, rStructFunc, typeParams, scope);
    RETURN_ON_ERROR(e_funcRet);

    auto e_parameters = context.MakeFuncParameters(sStructFunc->parameters, scope);
    RETURN_ON_ERROR_REFDECL(e_parameters, [parameters, bLastParamVariadic]);

    RThisKind thisKind = [this, rStruct]() -> RThisKind {
        if (sStructFunc->bStatic) return RThisKind_Static{};
        auto* structType = rFactory->MakeStructType(RAppliedDecl<RStructDecl>{rStruct, rStruct->MakeOpenTypeArgs(*rFactory)});
        return RThisKind_Ref{structType};
    }();

    // init
    rStructFunc->Init(RDeclKey::Func(RName::Normal(sStructFunc->name), parameters), move(thisKind), move(*e_funcRet), move(parameters), bLastParamVariadic);

    // AddFunc할땐 declKey가 필요하다. declKey는 FuncParamter가 필요하다
    rStruct->AddFunc(rStructFunc);
    return {};
}

SmExpected<MFuncBody> StructFuncTask::RunPhase7(SmPhase7Context& context)
{
    SmDeclContextPtr structFuncDeclContext = MakePtr<SmDeclContext_Decl<RStructFuncDecl>>(structDeclContext, rStructFunc, rStructFunc->MakeOpenTypeArgs(*rFactory));
    return context.Translate(structFuncDeclContext, rStructFunc, sStructFunc->bSequence, sStructFunc->body);
}

} // namespace
} // namespace Citron