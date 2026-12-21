// @public
#pragma once

#include <string>

#include "ESymbol/EDecl.h"
#include "ESymbol/ETypeDeclOuter.h"
#include "ESymbol/ENamespaceDeclContainerComponent.h"
#include "ESymbol/ETypeDeclContainerComponent.h"
#include "ESymbol/EFuncDeclContainerComponent.h"

namespace Citron {

class EModule
{
    std::string moduleName;

public:
    EModule(std::string&& moduleName);
};

}