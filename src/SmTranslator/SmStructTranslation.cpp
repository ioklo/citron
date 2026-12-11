#include "SmStructTranslation.h"

#include "Infra/Ptr.h"
#include "Infra/Exceptions.h"
#include "Infra/Expected.h"

#include "Syntax/Syntax.h"
#include "RSymbol/RTypes.h"
#include "RSymbol/RStructDecl.h"
#include "RSymbol/RStructVarDecl.h"
#include "RSymbol/RStructCtorDecl.h"
#include "RSymbol/RImplTraitDeclOuter.h"
#include "RSymbol/RFactory.h"

#include "CommonTranslation.h"
#include "SmPhaseManager.h"
#include "SmPhase4Context.h"
#include "SmPhase5Contexts.h"
#include "Misc.h"
#include "SmTypeTranslation.h"
#include "SmTypeResolveScope.h"
#include "SmDeclContext_Decl.h"
#include "SmStructFuncTranslation.h"
#include "SmStructVarTranslation.h"
#include "SmStructCtorTranslation.h"
#include "SmStructDtorTranslation.h"
#include "SmImplTraitTranslation.h"
#include "SmTraitTranslation.h"
#include "SmEnumTranslation.h"

#include "ISmPhaseTask.h"
#include "ISmPhase4Task.h"
#include "ISmPhase5Task.h"

using namespace std;

namespace Citron {

namespace {

class SmStructElemTranslator
{
    SmDeclContextPtr structDeclContext; // rStruct의 declContext
    RStructDecl* rStruct;
    RFactoryPtr rFactory;
    SmPhaseManager& phaseManager;

public:
    SmStructElemTranslator(InRefPtr<SmDeclContext> structDeclContext, RStructDecl* rStruct, InRefPtr<RFactory> rFactory, SmPhaseManager& phaseManager)
        : structDeclContext{structDeclContext.Share()}, rStruct{rStruct}, rFactory{rFactory.Share()}, phaseManager{phaseManager}
    {
    }

    SmExpected<void> operator()(auto* decl) { return Visit(decl); }

    SmExpected<void> Visit(SClassDecl* decl);
    SmExpected<void> Visit(SStructDecl* decl);
    SmExpected<void> Visit(SEnumDecl* decl);
    SmExpected<void> Visit(STraitDecl* decl);
    SmExpected<void> Visit(SImplTraitDecl* decl);
    SmExpected<void> Visit(STypeAliasDecl* decl);
    SmExpected<void> Visit(SStructFuncDecl* decl);
    SmExpected<void> Visit(SStructCtorDecl* decl);
    SmExpected<void> Visit(SStructDtorDecl* decl);
    SmExpected<void> Visit(SStructVarDecl* decl);
};

class SmStructTask
    : public ISmPhaseTask
    , public ISmPhase4Task
    , public ISmPhase5Task
{
    SmDeclContextPtr structDeclContext;
    RStructDecl* rStructDecl;
    SStructDecl* syntax;

public:
    SmStructTask(InRefPtr<SmDeclContext> structDeclContext, RStructDecl* rStructDecl, SStructDecl* syntax);
    RDecl* ISmPhase4Task_GetDecl() final;
    SmExpected<void> RunPhase4(SmPhase4Context& context) final;
    SmExpected<void> RunPhase5(SmPhase5Contexts& context) final;


private:
    SmExpected<void> SynthesizeMemberwiseCtor(SmPhase5Contexts& context);
};

} // namespace
} // namespace Citron

namespace Citron {

// prepare task
SmExpected<void> SmTranslateStruct(InRefPtr<SmDeclContext> outerDeclContext, RTypeDeclOuter outer, SStructDecl* syntax, InRefPtr<RFactory> rFactory, SmPhaseManager& phaseManager)
{
    RName name{RName::Normal(syntax->name)};
    auto* rStructDecl = rFactory->MakeDecl<RStructDecl>(RDeclKey::Normal(name), outer, move(name), rFactory);

    auto typeParams = MakeTypeParams(outer.GetDecl()->GetAllTypeParamCount(), rStructDecl, syntax->typeParams, rFactory);
    rStructDecl->InitTypeParams(move(typeParams));
    outer.AddType(rStructDecl);

    // TODO: RDecl::MakeOpenTypeArgs는 전체적으로 typeArgs를 다시만드는데, 이 rDecl만큼만 만들게 할 수 있을 것이다
    auto* openTypeArgs = rStructDecl->MakeOpenTypeArgs(*rFactory);
    SmDeclContextPtr structDeclContext = MakePtr<SmDeclContext_Decl<RStructDecl>>(outerDeclContext, rStructDecl, openTypeArgs);

    phaseManager.AddTask<SmStructTask>(move(structDeclContext), rStructDecl, syntax);

    // child     
    for (auto& memberDecl : syntax->memberDecls)
    {
        auto e_result = visit(SmStructElemTranslator{structDeclContext, rStructDecl, rFactory, phaseManager}, memberDecl);
        RETURN_ON_ERROR(e_result);
    }

    return {};
}

namespace {

SmExpected<void> SmStructElemTranslator::Visit(SClassDecl* decl)
{
    throw NotImplementedException{};
}

SmExpected<void> SmStructElemTranslator::Visit(SStructDecl* decl)
{
    auto accessor = MakeStructMemberAccessor(decl->accessModifier);
    RTypeDeclOuter_Struct outer{rStruct, accessor};
    return SmTranslateStruct(structDeclContext, outer, decl, rFactory, phaseManager);
}

SmExpected<void> SmStructElemTranslator::Visit(SEnumDecl* decl)
{
    auto accessor = MakeStructMemberAccessor(decl->accessModifier);
    RTypeDeclOuter_Struct outer{rStruct, accessor};
    return SmTranslateEnum(structDeclContext, outer, decl, rFactory, phaseManager);
}

SmExpected<void> SmStructElemTranslator::Visit(STraitDecl* decl)
{
    RTypeDeclOuter_Struct outer{rStruct, MakeStructMemberAccessor(decl->accessModifier)};
    return SmTranslateTrait(structDeclContext, outer, decl, rFactory, phaseManager);
}

SmExpected<void> SmStructElemTranslator::Visit(SImplTraitDecl* decl)
{
    return SmTranslateImplTrait(decl, structDeclContext, RImplTraitDeclOuter{rStruct}, rFactory, phaseManager);
}

SmExpected<void> SmStructElemTranslator::Visit(STypeAliasDecl* decl)
{
    // TODO: [79] type alias 구현
    throw NotImplementedException{};
}

SmExpected<void> SmStructElemTranslator::Visit(SStructFuncDecl* decl)
{
    return SmTranslateStructFunc(structDeclContext, rStruct, decl, rFactory, phaseManager);
}

SmExpected<void> SmStructElemTranslator::Visit(SStructCtorDecl* decl)
{
    return SmTranslateStructCtor(structDeclContext, rStruct, decl, rFactory, phaseManager);
}

SmExpected<void> SmStructElemTranslator::Visit(SStructDtorDecl* decl)
{
    return SmTranslateStructDtor(structDeclContext, rStruct, decl, rFactory, phaseManager);
}

SmExpected<void> SmStructElemTranslator::Visit(SStructVarDecl* decl)
{
    return SmTranslateStructVar(structDeclContext, rStruct, decl, rFactory, phaseManager);
}

SmStructTask::SmStructTask(InRefPtr<SmDeclContext> structDeclContext, RStructDecl* rStructDecl, SStructDecl* syntax)
    : structDeclContext{structDeclContext.Share()}, rStructDecl{rStructDecl}, syntax{syntax}
{
}

RDecl* SmStructTask::ISmPhase4Task_GetDecl()
{
    return rStructDecl;
}

SmExpected<void> SmStructTask::RunPhase4(SmPhase4Context& context)
{
    // NOTICE: struct, class의 base부분을 볼때는 base 전용 type lookup을 해야한다 
    // (type parameter는 검색이 되지만, {멤버 타입/base타입의 멤버타입}은 검색이 안되게) => SmTypeResolveScope_DeclHeader를 만들었다
    SmTypeResolveScope_DeclHeader scope{structDeclContext.get(), rStructDecl->GetTypeParams()};

    vector<RAppliedDecl<RTraitDecl>> rTraits;
    for (auto* sTrait : syntax->traits)
    {
        auto e_rTrait = context.MakeTrait(sTrait, scope);
        RETURN_ON_ERROR(e_rTrait);

        rTraits.push_back(move(*e_rTrait));
    }

    rStructDecl->InitTraits(move(rTraits));
    return {};
}

SmExpected<void> SmStructTask::RunPhase5(SmPhase5Contexts& context)
{
    return SynthesizeMemberwiseCtor(context);
}


SmExpected<void> SmStructTask::SynthesizeMemberwiseCtor(SmPhase5Contexts& context)
{
    // memberwise constructor, 시그니처만 만든다 (resolve identifier용)
    vector<RFuncParameter> rParameters;

    for (auto* rVarDecl : rStructDecl->GetUnboundVars())
        rParameters.emplace_back(RFuncParameterKind::Init, rVarDecl->GetUnboundDeclType(), rVarDecl->GetName());

    auto* rCtor = context.rFactory->MakeDecl<RStructCtorDecl>(rStructDecl, RStructMemberAccessor::Public, RStructCtorKind::Memberwise);
    rCtor->Init(RDeclKey::Ctor(rParameters), vector<RTypeParam*>{}, move(rParameters), /*bLastParameterVariadic*/false);

    rStructDecl->AddCtor(rCtor);
    return {};
}

} // namespace
} // namespace Citron
