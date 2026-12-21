// @public
#pragma once
#include "ESymbol/ESymbolConfig.h"

#include <vector>
#include <optional>
#include <string>

#include "ESymbol/EStructCtorDecl.h"
#include "ESymbol/EStructFuncDecl.h"
#include "ESymbol/EStructVarDecl.h"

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

class EStructDecl
    : public EDecl
    , public ETypeDecl
    , public ETypeDeclOuter
    , private ETypeDeclContainerComponent
    , private EFuncDeclContainerComponent<EStructFuncDecl>
{
    struct BaseTypes
    {
        EType* baseStruct;
        std::vector<EType*> interfaces;
    };

    ETypeDeclOuter* outer;
    EAccessor accessor;

    EName name;
    std::vector<std::string> typeParams;

    std::vector<EStructCtorDecl*> ctors;
    int trivialCtorIndex; // can be -1

    std::vector<EStructVarDecl*> vars;

    std::optional<BaseTypes> o_baseTypes;

public:
    void Accept(EDeclVisitor& visitor) override { visitor.Visit(this); }
    void Accept(ETypeDeclVisitor& visitor) override { visitor.Visit(this); }
    void Accept(ETypeDeclOuterVisitor& visitor) override { visitor.Visit(this); }
};

}