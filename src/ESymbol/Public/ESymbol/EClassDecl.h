// @public
#pragma once
#include "ESymbol/ESymbolConfig.h"

#include <vector>
#include <optional>
#include <variant>
#include <string>
#include "Infra/Hash.h"

#include "ESymbol/EClassCtorDecl.h"
#include "ESymbol/EClassFuncDecl.h"
#include "ESymbol/EClassVarDecl.h"

#include "ESymbol/EDecl.h"
#include "ESymbol/ETypeDecl.h"
#include "ESymbol/ETypeDeclOuter.h"
#include "ESymbol/ETypeDeclContainerComponent.h"
#include "ESymbol/EFuncDeclContainerComponent.h"
#include "ESymbol/ETypeDeclOuter.h"

#include "ESymbol/EAccessor.h"
#include "ESymbol/ENames.h"

namespace Citron
{

class EType;

class EClassDecl
    : public EDecl
    , public ETypeDecl
    , public ETypeDeclOuter
    , private ETypeDeclContainerComponent
    , private EFuncDeclContainerComponent<EClassFuncDecl>
{
    struct BaseTypes
    {
        EType* baseClass;
        std::vector<EType*> interfaces;
    };

    ETypeDeclOuter* outer;
    EAccessor accessor;

    EName name;
    std::vector<std::string> typeParams;

    std::vector<EClassCtorDecl*> ctors;
    int trivialCtorIndex; // can be -1

    std::vector<EClassVarDecl*> vars;

    std::optional<BaseTypes> o_baseTypes;

public:
    void Accept(EDeclVisitor& visitor) override { visitor.Visit(this); }
    void Accept(ETypeDeclVisitor& visitor) override { visitor.Visit(this); }
    void Accept(ETypeDeclOuterVisitor& visitor) override { visitor.Visit(this); }
};

}