#pragma once
#include "Infra/RefPtr.h"
#include "SmExpected.h"

namespace Citron {

class SEnumElemDecl;
class REnumDecl;
class RFactory;
class SmPhaseManager;
class SmDeclContext;

SmExpected<void> SmTranslateEnumElem(SEnumElemDecl* sEnumElem, REnumDecl* rEnum, InRefPtr<SmDeclContext> outerContext, InRefPtr<RFactory> rFactory, SmPhaseManager& phaseManager);

} // namespace Citron