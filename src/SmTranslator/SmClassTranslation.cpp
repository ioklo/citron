#include "SmClassTranslation.h"
#include "Infra/RefPtr.h"
#include "Infra/Expected.h"
#include "Syntax/Syntax.h"
#include "RSymbol/RTypeDeclOuter.h"
#include "RSymbol/RNames.h"
#include "RSymbol/RFactory.h"
#include "RSymbol/RDeclKey.h"
#include "RSymbol/RClassDecl.h"
#include "RSymbol/RImplTraitDeclOuter.h"
#include "CommonTranslation.h"
#include "SmDeclContext_ClassDecl.h"
#include "SmStructTranslation.h"
#include "SmEnumTranslation.h"
#include "SmTraitTranslation.h"
#include "SmImplTraitTranslation.h"

using namespace std;

namespace Citron {

using SmDeclContextPtr = shared_ptr<class SmDeclContext>;

namespace {

class SmClassElemTranslator
{
    SmDeclContextPtr classDeclContext;
    RClassDecl* rClass;
    RFactoryPtr rFactory;
    SmPhaseManager& phaseManager;

public:
    SmClassElemTranslator(InRefPtr<SmDeclContext> classDeclContext, RClassDecl* outer, InRefPtr<RFactory> rFactory, SmPhaseManager& phaseManager)
        : classDeclContext{classDeclContext.Share()}, rClass{outer}, rFactory{rFactory.Share()}, phaseManager{phaseManager}
    {
    }

    SmExpected<void> operator()(auto* decl) { return Visit(decl); }

    SmExpected<void> Visit(SClassDecl* decl);
    SmExpected<void> Visit(SStructDecl* decl);
    SmExpected<void> Visit(SEnumDecl* decl);
    SmExpected<void> Visit(STraitDecl* decl);
    SmExpected<void> Visit(SImplTraitDecl* decl);
    SmExpected<void> Visit(STypeAliasDecl* elem);
    SmExpected<void> Visit(SClassFuncDecl* decl);
    SmExpected<void> Visit(SClassCtorDecl* decl);
    SmExpected<void> Visit(SClassVarDecl* decl);
};

} // namespace

} // namespace Citron


namespace Citron {

SmExpected<void> SmTranslateClass(InRefPtr<SmDeclContext> outerDeclContext, RTypeDeclOuter outer, SClassDecl* syntax, InRefPtr<RFactory> rFactory, SmPhaseManager& phaseManager)
{
    RName name{RName::Normal(syntax->name)};
    auto* rClassDecl = MakeRDeclWithTypeParams<RClassDecl>(
        outer.GetDecl()->GetAllTypeParamCount(), syntax->typeParams, rFactory, 
        RDeclKey::Normal(name), outer, move(name), rFactory);
    outer.AddType(rClassDecl);

    assert(false);
    return {};

    // TODO: RDecl::MakeOpenTypeArgs는 전체적으로 typeArgs를 다시만드는데, 이 rDecl만큼만 만들게 할 수 있을 것이다
    // auto* openTypeArgs = rClassDecl->MakeOpenTypeArgs(*rFactory);
    // auto classDeclContext = MakePtr<SmDeclContext_ClassDecl>(*outerDeclContext, rClassDecl, openTypeArgs);
    // phaseManager.AddTask<SmClassTask>(move(classDeclContext), rClassDecl, syntax);

    //// child     
    //for (auto& memberDecl : syntax->memberDecls)
    //{
    //    visit(SmClassElemTranslator{classDeclContext, rStructDecl, rFactory, phaseManager}, memberDecl);
    //}*
}

namespace {

SmExpected<void> SmClassElemTranslator::Visit(SClassDecl* decl)
{
    throw NotImplementedException{};
}

SmExpected<void> SmClassElemTranslator::Visit(SStructDecl* decl)
{
    auto accessor = MakeClassMemberAccessor(decl->accessModifier);
    RTypeDeclOuter_Class outer{rClass, accessor};
    return SmTranslateStruct(classDeclContext, outer, decl, rFactory, phaseManager);
}

SmExpected<void> SmClassElemTranslator::Visit(SEnumDecl* decl)
{
    auto accessor = MakeClassMemberAccessor(decl->accessModifier);
    RTypeDeclOuter_Class outer{rClass, accessor};
    auto e_result = SmTranslateEnum(classDeclContext, outer, decl, rFactory, phaseManager);
    RETURN_ON_ERROR(e_result);

    return {};
}

SmExpected<void> SmClassElemTranslator::Visit(STraitDecl* decl)
{
    RTypeDeclOuter_Class outer{rClass, MakeClassMemberAccessor(decl->accessModifier)};
    auto e_result = SmTranslateTrait(classDeclContext, outer, decl, rFactory, phaseManager);
    RETURN_ON_ERROR(e_result);
    return {};
}

SmExpected<void> SmClassElemTranslator::Visit(SImplTraitDecl* decl)
{
    auto e_result = SmTranslateImplTrait(decl, classDeclContext, RImplTraitDeclOuter{rClass}, rFactory, phaseManager);
    RETURN_ON_ERROR(e_result);
    return {};
}

SmExpected<void> SmClassElemTranslator::Visit(STypeAliasDecl* elem)
{
    // TODO: [79] type alias 구현
    throw NotImplementedException{};
}

SmExpected<void> SmClassElemTranslator::Visit(SClassFuncDecl* decl)
{
    throw NotImplementedException{};
}

SmExpected<void> SmClassElemTranslator::Visit(SClassCtorDecl* decl)
{
    throw NotImplementedException{};
}

SmExpected<void> SmClassElemTranslator::Visit(SClassVarDecl* decl)
{
    throw NotImplementedException{};
}

} // namespace
} // namespace Citron
