#pragma once
#include "Infra/RefPtr.h"
#include "SmExpected.h"

namespace Citron {

class RStructDecl;
class SStructFuncDecl;
class RFactory;
class SmDeclContext;

class SmPhaseManager;

SmExpected<void> SmTranslateStructFunc(InRefPtr<SmDeclContext> structDeclContext, RStructDecl* rStructDecl, SStructFuncDecl* sStructFuncDecl, InRefPtr<RFactory> rFactory, SmPhaseManager& phaseManager);

} // namespace Citron