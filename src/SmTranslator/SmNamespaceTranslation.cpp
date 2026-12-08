#include "SmNamespaceTranslation.h"
#include "Infra/Ptr.h"
#include "Infra/Expected.h"
#include "Syntax/Syntax.h"
#include "RSymbol/RNames.h"
#include "RSymbol/RNamespace.h"
#include "RSymbol/RFactory.h"
#include "RSymbol/RTypeDeclOuter.h"
#include "RSymbol/RImplTraitDeclOuter.h"
#include "SmDeclContext_Decl.h"
#include "SmGlobalFuncTranslation.h"
#include "SmStructTranslation.h"
#include "SmEnumTranslation.h"
#include "SmTraitTranslation.h"
#include "SmImplTraitTranslation.h"
#include "CommonTranslation.h"

namespace Citron {

class SmNamespaceElemTranslator
{
    SmDeclContextPtr namespaceDeclContext;
    RNamespace* curNS;
    RFactoryPtr rFactory;
    SmPhaseManager& phaseManager;

public:
    SmNamespaceElemTranslator(InRefPtr<SmDeclContext> namespaceDeclContext, RNamespace* curNS, InRefPtr<RFactory> rFactory, SmPhaseManager& phaseManager)
        : namespaceDeclContext{namespaceDeclContext.Share()}, curNS{curNS}, rFactory{rFactory.Share()}, phaseManager{phaseManager}
    {
    }

    SmExpected<void> operator()(auto* elem) { return Visit(elem); }

    SmExpected<void> Visit(SGlobalFuncDecl* elem);
    SmExpected<void> Visit(SNamespaceDecl* elem);
    SmExpected<void> Visit(SClassDecl* elem);
    SmExpected<void> Visit(SStructDecl* elem);
    SmExpected<void> Visit(SEnumDecl* elem);
    SmExpected<void> Visit(STraitDecl* elem);
    SmExpected<void> Visit(SImplTraitDecl* elem);
    SmExpected<void> Visit(STypeAliasDecl* elem);
};

} // namespace Citron

// implementations
namespace Citron {

SmExpected<void> SmTranslateNamespace(SNamespaceDecl* elem, InRefPtr<SmDeclContext> declContext, RNamespace* curNS, InRefPtr<RFactory> rFactory, SmPhaseManager& phaseManager)
{
    SmDeclContextPtr curDeclContext = declContext.Share();
    RNamespace* curNamespace = curNS;

    for (size_t i = 0, size = elem->names.size(); i < size; i++)
    {
        auto& name = elem->names[i];

        RNamespace* childNamespace = curNamespace->GetNamespace(RName::Normal(name));
        if (!childNamespace)
        {
            childNamespace = rFactory->MakeChildNamespaceDecl(curNamespace, name, rFactory);
            curNamespace->AddNamespace(childNamespace);
        }
        auto childDeclContext = MakePtr<SmDeclContext_Decl<RNamespace>>(curDeclContext, childNamespace, rFactory->MakeEmptyTypeArguments());

        curNamespace = childNamespace;
        curDeclContext = childDeclContext;
    }

    for (auto& nsElem : elem->elements)
    {
        auto e_result = visit(SmNamespaceElemTranslator{curDeclContext, curNamespace, rFactory, phaseManager}, nsElem);
        RETURN_ON_ERROR(e_result);
    }

    return {};
}

SmExpected<void> SmNamespaceElemTranslator::Visit(SGlobalFuncDecl* elem)
{
    return SmTranslateGlobalFunc(namespaceDeclContext, elem, curNS, rFactory, phaseManager);
}

SmExpected<void> SmNamespaceElemTranslator::Visit(SNamespaceDecl* elem)
{
    return SmTranslateNamespace(elem, namespaceDeclContext, curNS, rFactory, phaseManager);
}

SmExpected<void> SmNamespaceElemTranslator::Visit(SClassDecl* elem)
{
    throw NotImplementedException{};
}

SmExpected<void> SmNamespaceElemTranslator::Visit(SStructDecl* elem)
{
    auto accessor = MakeNamespaceMemberAccessor(elem->accessModifier);
    RTypeDeclOuter_Namespace outer{curNS, accessor};
    return SmTranslateStruct(namespaceDeclContext, outer, elem, rFactory, phaseManager);
}

SmExpected<void> SmNamespaceElemTranslator::Visit(SEnumDecl* elem)
{
    auto accessor = MakeNamespaceMemberAccessor(elem->accessModifier);
    RTypeDeclOuter_Namespace outer{curNS, accessor};
    return SmTranslateEnum(namespaceDeclContext, outer, elem, rFactory, phaseManager);
}

SmExpected<void> SmNamespaceElemTranslator::Visit(STraitDecl* decl)
{
    RTypeDeclOuter_Namespace outer{curNS, MakeNamespaceMemberAccessor(decl->accessModifier)};
    return SmTranslateTrait(namespaceDeclContext, outer, decl, rFactory, phaseManager);
}

SmExpected<void> SmNamespaceElemTranslator::Visit(SImplTraitDecl* decl)
{
    return SmTranslateImplTrait(decl, namespaceDeclContext, RImplTraitDeclOuter{curNS}, rFactory, phaseManager);
}

SmExpected<void> SmNamespaceElemTranslator::Visit(STypeAliasDecl* elem)
{
    // TODO: [79] type alias 구현
    throw NotImplementedException{};
}

} // namespace Citron