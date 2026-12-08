#pragma once
#include "Infra/RefPtr.h"
#include "SmExpected.h"

namespace Citron {

class SStructDecl;
class RTypeDeclOuter;
class RFactory;
class SmPhaseManager;
class SmDeclContext;

SmExpected<void> SmTranslateStruct(InRefPtr<SmDeclContext> outerDeclContext, RTypeDeclOuter outer, SStructDecl* syntax, InRefPtr<RFactory> rFactory, SmPhaseManager& phaseManager);

} // namespace Citron