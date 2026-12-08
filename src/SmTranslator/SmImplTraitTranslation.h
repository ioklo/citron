#pragma once
#include "Infra/RefPtr.h"
#include "SmExpected.h"

namespace Citron {

class SImplTraitDecl;
class RImplTraitDeclOuter;
class RFactory;

class SmPhaseManager;
class SmDeclContext;

SmExpected<void> SmTranslateImplTrait(SImplTraitDecl* sImplDecl, InRefPtr<SmDeclContext> outerDeclContext, RImplTraitDeclOuter rOuter, InRefPtr<RFactory> rFactory, SmPhaseManager& phaseManager);
} // namespace Citron
