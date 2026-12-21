// @public
#pragma once

#include "ESymbol/EDecl.h"
#include "ESymbol/EType.h"

#include "ESymbol/EAccessor.h"
#include "ESymbol/ENames.h"

namespace Citron
{

class EType;

class EStructVarDecl
    : public EDecl
{
    EStructDecl* _struct;

    EAccessor accessor;
    bool bStatic;
    EType* declType;
    EName name;

public:
    void Accept(EDeclVisitor& visitor) override { visitor.Visit(this); }
};



}