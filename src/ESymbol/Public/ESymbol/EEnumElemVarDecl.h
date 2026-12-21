// @public
#pragma once

#include <optional>

#include "ESymbol/EDecl.h"
#include "ESymbol/ENames.h"

namespace Citron {

class EType;

class EEnumElemVarDecl
    : public EDecl
{
    EEnumElemDecl* outer;
    EName name;

    EType* declType; // lazy-init

public:
    void Accept(EDeclVisitor& visitor) override { visitor.Visit(this); }
};


}