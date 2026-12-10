#pragma once
#include "Infra/RefPtr.h"
#include "SmExpected.h"

namespace Citron {

class SImplTraitFuncDecl;

class RImplTraitFuncDecl;
class RFactory;

class SmPhaseManager;
class SmDeclContext;

SmExpected<void> SmTranslateImplTraitFunc(InRefPtr<SmDeclContext> outerDeclContext, SImplTraitFuncDecl* sImplTraitFuncDecl, RImplTraitDecl* rImplTraitDecl, InRefPtr<RFactory> rFactory, SmPhaseManager& phaseManager)

} // namespace Citron
