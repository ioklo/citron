// @public
#pragma once
#include "ESymbol/ESymbolConfig.h"

#include <string>

#include "ESymbol/EDecl.h"
#include "ESymbol/ETypeDeclOuter.h"
#include "ESymbol/ENamespaceDeclContainerComponent.h"
#include "ESymbol/ETypeDeclContainerComponent.h"
#include "ESymbol/EFuncDeclContainerComponent.h"
#include "ESymbol/EGlobalFuncDecl.h"

namespace Citron
{

class ENamespaceDecl
    : public EDecl
    , public ETypeDeclOuter
    , private ENamespaceDeclContainerComponent
    , private ETypeDeclContainerComponent
    , private EFuncDeclContainerComponent<EGlobalFuncDecl>
{
    ENamespaceDecl* outer;
    std::string name;

public:
    ESYMBOL_API ENamespaceDecl(ENamespaceDecl* outer, std::string name);

    const std::string& GetName() { return name; }

    using ENamespaceDeclContainerComponent::AddNamespace;
    using ENamespaceDeclContainerComponent::GetNamespace;

    void Accept(EDeclVisitor& visitor) override { visitor.Visit(this); }
    void Accept(ETypeDeclOuterVisitor& visitor) override { visitor.Visit(this); }
};

}
