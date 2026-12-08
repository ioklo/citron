#pragma once
#include "Infra/RefPtr.h"
#include "SmExpected.h"

namespace Citron {

class RTraitDecl;
class STraitFuncDecl;
class SmPhaseManager;
class RFactory;
class SmDeclContext;

SmExpected<void> SmTranslateTraitFunc(InRefPtr<SmDeclContext> traitDeclContext, RTraitDecl* rTraitDecl, STraitFuncDecl* sTraitFuncDecl, InRefPtr<RFactory> rFactory, SmPhaseManager& phaseManager);

} // namespace Citron
