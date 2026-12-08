#pragma once
#include "Infra/RefPtr.h"
#include "SmExpected.h"

namespace Citron {

class SNamespaceDecl;
class SmDeclContext;

class RNamespace;
class RFactory;

class SmPhaseManager;

SmExpected<void> SmTranslateNamespace(SNamespaceDecl* elem, InRefPtr<SmDeclContext> declContext, RNamespace* curNS, InRefPtr<RFactory> rFactory, SmPhaseManager& phaseManager);


} // namespace Citron
