#pragma once
#include "Infra/RefPtr.h"
#include "SmExpected.h"

namespace Citron {

class RNamespace;
class SGlobalFuncDecl;
class RGlobalFuncDecl;
class RFactory;
class SmDeclContext;
class SmPhaseManager;

SmExpected<void> SmTranslateGlobalFunc(InRefPtr<SmDeclContext> outerDeclContext, SGlobalFuncDecl* sGlobalFuncDecl, RNamespace* rOuter, InRefPtr<RFactory> rFactory, SmPhaseManager& phaseManager);


} // namespace Citron