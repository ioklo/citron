#include "SmTypeAliasTranslation.h"
#include "RSymbol/RTypeDeclOuter.h"
#include "RSymbol/RTypeAliasDecl.h"
#include "RSymbol/RFactory.h"
#include "SmDeclContext.h"
#include "SmPhaseManager.h"
#include "CommonTranslation.h"
#include "ISmPhaseTask.h"
#include "ISmPhase2Task.h"

using namespace std;

namespace Citron {
namespace {

class SmTypeAliasTask : ISmPhaseTask, ISmPhase2Task
{
    RTypeAliasDecl* rTypeAliasDecl;

public:
    SmExpected<void> RunPhase2(SmPhase2Context& context) final;
};

} // namespace 
} // namespace Citron 

// implementations

namespace Citron {

SmExpected<void> SmTranslateTypeAlias(STypeAliasDecl* sDecl, RTypeDeclOuter&& rOuter, InRefPtr<SmDeclContext> outerDeclContext, InRefPtr<RFactory> rFactory, SmPhaseManager& phaseManager)
{
    auto rKey = RDeclKey::Normal(RName::Normal(sDecl->name));
    auto rName = RName::Normal(sDecl->name);

    auto* rTypeAliasDecl = MakeRDeclWithTypeParams<RTypeAliasDecl>(
        rOuter.GetDecl()->GetAllTypeParamCount(), sDecl->typeParams, rFactory,
        move(rKey), move(rOuter), rName);

    phaseManager.AddTask<SmTypeAliasTask>();
}

namespace {

SmExpected<void> SmTypeAliasTask::RunPhase2(SmPhase2Context& context)
{
    // Phase2에서 직접적으로 

    SmTranslateS



    // RTypeAliasTarget을 구하고


    
    rTypeAliasDecl->Init();
}

} // namespace
} // namespace Citron