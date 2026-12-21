// @public
#pragma once

#include <vector>

#include "ESymbol/EDecl.h"
#include "ESymbol/EBodyDeclOuter.h"
#include "ESymbol/EFuncDecl.h"
#include "ESymbol/ECommonFuncDeclComponent.h"

#include "ESymbol/EAccessor.h"

namespace Citron
{

class EStructCtorDecl
    : public EDecl
    , public EBodyDeclOuter
    , public EFuncDecl
    , private ECommonFuncDeclComponent
{
    EStructDecl* _struct;
    EAccessor accessor;
    std::vector<EFuncParameter> parameters;
    bool bTrivial;

public:
    void Accept(EDeclVisitor& visitor) override { visitor.Visit(this); }
    void Accept(EBodyDeclOuterVisitor& visitor) override { visitor.Visit(*this); }
    void Accept(EFuncDeclVisitor& visitor) override { visitor.Visit(this); }
};


}