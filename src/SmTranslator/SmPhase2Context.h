#pragma once
#include "RSymbol/RAppliedDecl.h"

namespace Citron {

class STypeExp;
class RType;
class RTraitDecl;
class RFactory;
class SmTypeResolveScope;

class SmPhase2Context
{
    RFactory* rFactory;

public:
    SmPhase2Context(RFactory* rFactory) : rFactory{rFactory} {}
};

} // namespace Citron