#pragma once
#include "Infra/RefPtr.h"
#include "SmExpected.h"

namespace Citron {

class RStructDecl;
class SStructVarDecl;

class SmPhaseManager;

class RFactory;
class SmDeclContext;

SmExpected<void> SmTranslateStructVar(InRefPtr<SmDeclContext> structDeclContext, RStructDecl* rOuter, SStructVarDecl* syntax, InRefPtr<RFactory> rFactory, SmPhaseManager& phaseManager);

} // namespace Citron