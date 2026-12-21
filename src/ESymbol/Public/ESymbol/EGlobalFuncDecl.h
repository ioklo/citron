// @public
#pragma once

#include <vector>
#include <optional>

#include "ESymbol/EDecl.h"
#include "ESymbol/EBodyDeclOuter.h"
#include "ESymbol/EFuncDecl.h"
#include "ESymbol/EFuncReturn.h"
#include "ESymbol/EFuncParameter.h"

#include "ESymbol/EAccessor.h"
#include "ESymbol/ENames.h"

namespace Citron {

class EGlobalFuncDecl
    : public EDecl
    , public EBodyDeclOuter
    , public EFuncDecl
{
    struct FuncReturnAndParams
    {
        EFuncReturn funcReturn;
        std::vector<EFuncParameter> parameters;
    };

    ENamespaceDecl* outer;
    EAccessor accessor;
    EName name;
    std::vector<EName> typeParams;

    std::optional<FuncReturnAndParams> funcReturnAndParams;

public:
    void Accept(EDeclVisitor& visitor) override { visitor.Visit(this); }
    void Accept(EBodyDeclOuterVisitor& visitor) override { visitor.Visit(*this); }
    void Accept(EFuncDeclVisitor& visitor) override { visitor.Visit(this); }
};

}