#pragma once
#include "Infra/RefPtr.h"
#include "SmExpected.h"

namespace Citron {

class STypeAliasDecl;
class RTypeDeclOuter;
class RFactory;
class SmDeclContext;
class SmPhaseManager;

SmExpected<void> SmTranslateTypeAlias(STypeAliasDecl* sDecl, RTypeDeclOuter rOuter, InRefPtr<SmDeclContext> outerDeclContext, InRefPtr<RFactory> rFactory, SmPhaseManager& phaseManager);


} // namespace Citron
