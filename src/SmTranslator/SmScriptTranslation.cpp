#include "SmScriptTranslation.h"
#include <memory>
#include <cassert>
#include "Infra/Ptr.h"
#include "Infra/Ref.h"
#include "Infra/Expected.h"
#include "Syntax/Syntax.h"
#include "RSymbol/RNamespace.h"
#include "SmNamespaceTranslation.h"
#include "SmGlobalFuncTranslation.h"
#include "RSymbol/RNames.h"
#include "RSymbol/RFactory.h"
#include "RSymbol/RTypeDeclOuter.h"
#include "RSymbol/RImplTraitDeclOuter.h"
#include "SmDeclContext_Decl.h"
#include "CommonTranslation.h"
#include "SmStructTranslation.h"
#include "SmEnumTranslation.h"
#include "SmTraitTranslation.h"
#include "SmImplTraitTranslation.h"

using namespace std;

namespace Citron {

class SNamespaceDecl;
class SGlobalFuncDecl;
class SClassDecl;
class SStructDecl;
class SEnumDecl;
class STraitDecl;
class SImplTraitDecl;

class RNamespace;
using RFactoryPtr = std::shared_ptr<class RFactory>;

using SmDeclContextPtr = std::shared_ptr<class SmDeclContext>;

namespace {

class SmScriptElemTranslator
{
    SmDeclContextPtr rootDeclContext;
    RNamespace* rootNamespace;
    RFactoryPtr rFactory;
    SmPhaseManager& phaseManager;

public:
    SmScriptElemTranslator(InRefPtr<SmDeclContext> rootDeclContext, RNamespace* rootNamespace, InRefPtr<RFactory> rFactory, SmPhaseManager& phaseManager)
        : rootDeclContext{rootDeclContext.Share()}, rootNamespace{rootNamespace}, rFactory{rFactory.Share()}, phaseManager{phaseManager}
    {
    }

    SmExpected<void> operator()(auto* elem) { return Visit(elem); }

    SmExpected<void> Visit(SNamespaceDecl* elem);
    SmExpected<void> Visit(SGlobalFuncDecl* elem);
    SmExpected<void> Visit(SClassDecl* elem);
    SmExpected<void> Visit(SStructDecl* elem);
    SmExpected<void> Visit(SEnumDecl* elem);
    SmExpected<void> Visit(STraitDecl* elem);
    SmExpected<void> Visit(SImplTraitDecl* elem);
    SmExpected<void> Visit(STypeAliasDecl* elem);
};

} // namespace

} // namespace Citron

namespace Citron {

// TODO: 에러 처리
SmExpected<void> SmTranslateScript(SScript* sScript, RModule* rModule, InRefPtr<RFactory> rFactory, SmPhaseManager& phaseManager)
{
    auto* emptyTypeArgs = rFactory->MakeEmptyTypeArguments();
    auto* rootNamespace = rFactory->MakeRootNamespaceDecl(rModule, rFactory);
    SmDeclContextPtr rootDeclContext = MakePtr<SmDeclContext_Decl<RNamespace>>(SmDeclContextPtr{nullptr}, rootNamespace, emptyTypeArgs);

    for (auto& elem : sScript->elements)
    {
        SmScriptElemTranslator translator{rootDeclContext, rootNamespace, rFactory, phaseManager};
        auto e_result = visit(translator, elem);
        RETURN_ON_ERROR(e_result);
    }

    return {};
}

namespace {

SmExpected<void> SmScriptElemTranslator::Visit(SNamespaceDecl* elem)
{
    // A.B.C가 있을 경우, 하위 네임스페이스를 찾는다. 없으면 만들어 나간다

    // 첫번째는 모듈에서 찾는다
    assert(1 <= elem->names.size());

    auto curNamespace = rootNamespace->GetNamespace(RName::Normal(elem->names[0]));
    if (!curNamespace)
    {
        curNamespace = rFactory->MakeChildNamespaceDecl(rootNamespace, elem->names[0], rFactory);
        rootNamespace->AddNamespace(curNamespace);
    }

    auto* emptyTypeArgs = rFactory->MakeEmptyTypeArguments();
    SmDeclContextPtr curDeclContext = MakePtr<SmDeclContext_Decl<RNamespace>>(SmDeclContextPtr{nullptr}, curNamespace, emptyTypeArgs);

    return SmTranslateNamespace(elem, curDeclContext, curNamespace, rFactory, phaseManager);
}

SmExpected<void> SmScriptElemTranslator::Visit(SGlobalFuncDecl* elem)
{
    return SmTranslateGlobalFunc(rootDeclContext, elem, rootNamespace, rFactory, phaseManager);
}

SmExpected<void> SmScriptElemTranslator::Visit(SClassDecl* elem)
{
    throw NotImplementedException{};
}

SmExpected<void> SmScriptElemTranslator::Visit(SStructDecl* elem)
{
    auto accessor = MakeNamespaceMemberAccessor(elem->accessModifier);
    RTypeDeclOuter_Namespace outer{rootNamespace, accessor};
    return SmTranslateStruct(rootDeclContext, outer, elem, rFactory, phaseManager);
}

SmExpected<void> SmScriptElemTranslator::Visit(SEnumDecl* elem)
{
    auto accessor = MakeNamespaceMemberAccessor(elem->accessModifier);
    RTypeDeclOuter_Namespace outer{rootNamespace, accessor};
    return SmTranslateEnum(rootDeclContext, outer, elem, rFactory, phaseManager);
}

SmExpected<void> SmScriptElemTranslator::Visit(STraitDecl* elem)
{
    RTypeDeclOuter_Namespace outer{rootNamespace, MakeNamespaceMemberAccessor(elem->accessModifier)};
    return SmTranslateTrait(rootDeclContext, outer, elem, rFactory, phaseManager);
}

SmExpected<void> SmScriptElemTranslator::Visit(SImplTraitDecl* elem)
{
    return SmTranslateImplTrait(elem, rootDeclContext, RImplTraitDeclOuter{rootNamespace}, rFactory, phaseManager);
}

SmExpected<void> SmScriptElemTranslator::Visit(STypeAliasDecl* sElem)
{
    RTypeDeclOuter_Namespace rOuter{rootNamespace, MakeNamespaceMemberAccessor(sElem->accessModifier)};

    return SmTranslateTypeAlias(sElem, rOuter, rootDeclContext, rFactory, phaseManager);
}

} // namespace

} // namespace Citron