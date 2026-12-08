#pragma once
#include "Infra/RefPtr.h"
#include "SmExpected.h"

namespace Citron {

class STraitDecl;
class RTypeDeclOuter;
class RFactory;
class SmPhaseManager;
class SmDeclContext;

SmExpected<void> SmTranslateTrait(InRefPtr<SmDeclContext> outerDeclContext, RTypeDeclOuter outer, STraitDecl* sTrait, InRefPtr<RFactory> rFactory, SmPhaseManager& phaseManager);

} // namespace Citron