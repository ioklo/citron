// @public
#pragma once

#include <vector>
#include <string>


#include "ESymbol/EDecl.h"
#include "ESymbol/ETypeDecl.h"
#include "ESymbol/ETypeDeclOuter.h"

#include "ESymbol/EAccessor.h"
#include "ESymbol/ENames.h"

namespace Citron
{

class EInterfaceDecl
    : public EDecl
    , public ETypeDecl
{
    ETypeDeclOuter* outer;
    EAccessor accessor;

    EName name;
    std::vector<std::string> typeParams;

public:
    void Accept(EDeclVisitor& visitor) override { visitor.Visit(this); }
    void Accept(ETypeDeclVisitor& visitor) override { visitor.Visit(this); }
};

}