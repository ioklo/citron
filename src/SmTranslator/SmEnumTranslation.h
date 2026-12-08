#pragma once
#include "Infra/RefPtr.h"
#include "SmExpected.h"

namespace Citron {

class SEnumDecl;
class RTypeDeclOuter;
class RFactory;
class SmPhaseManager;
class SmDeclContext;

SmExpected<void> SmTranslateEnum(InRefPtr<SmDeclContext> outerDeclContext, RTypeDeclOuter outer, SEnumDecl* sEnum, InRefPtr<RFactory> rFactory, SmPhaseManager& phaseManager);

} // namespace Citron