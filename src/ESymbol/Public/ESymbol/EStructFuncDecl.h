// @public
#pragma once

#include <vector>
#include <string>

#include "ESymbol/EDecl.h"
#include "ESymbol/EBodyDeclOuter.h"
#include "ESymbol/EFuncDecl.h"
#include "ESymbol/ECommonFuncDeclComponent.h"

#include "ESymbol/EAccessor.h"
#include "ESymbol/ENames.h"

namespace Citron
{

class EStructFuncDecl
    : public EDecl
    , public EBodyDeclOuter
    , public EFuncDecl
    , private ECommonFuncDeclComponent
{
    EStructDecl* _struct;
    EAccessor accessor;
    EName name;
    std::vector<std::string> typeParams;
    bool bStatic;

public:
    void Accept(EDeclVisitor& visitor) override { visitor.Visit(this); }
    void Accept(EBodyDeclOuterVisitor& visitor) override { visitor.Visit(*this); }
    void Accept(EFuncDeclVisitor& visitor) override { visitor.Visit(this); }
};

}