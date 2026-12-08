#pragma once
#include "Infra/RefPtr.h"
#include "SmExpected.h"

namespace Citron {

class RStructDecl;
class SStructDtorDecl;
class SmPhaseManager;
class RFactory;
class SmDeclContext;

SmExpected<void> SmTranslateStructDtor(InRefPtr<SmDeclContext> structDeclContext, RStructDecl* rStruct, SStructDtorDecl* sStructDtor, InRefPtr<RFactory> rFactory, SmPhaseManager& phaseManager);

} // namespace Citron