#pragma once
#include "Infra/RefPtr.h"
#include "SmExpected.h"

namespace Citron {

class SScript;
class RModule;
class RFactory;
class SmPhaseManager;

SmExpected<void> SmTranslateScript(SScript* sScript, RModule* rModule, InRefPtr<RFactory> rFactory, SmPhaseManager& phaseManager);

} // namespace Citron
