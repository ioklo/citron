#include "SmTraitTypeTranslation.h"
#include "Infra/Ptr.h"
#include "Infra/Expected.h"
#include "Syntax/Syntax.h"
#include "RSymbol/RDeclKey.h"
#include "RSymbol/RFactory.h"
#include "RSymbol/RTraitTypeDecl.h"
#include "SmPhaseManager.h"
#include "SmPhase4Context.h"
#include "ISmPhaseTask.h"
#include "ISmPhase4Task.h"
#include "SmTypeResolveScope.h"

using namespace std;

namespace Citron {

using SmDeclContextPtr = shared_ptr<class SmDeclContext>;

namespace {

class SmTraitTypeTask 
    : public ISmPhaseTask
    , public ISmPhase4Task
{
    SmDeclContextPtr traitDeclContext;
    STraitTypeDecl* sTraitTypeDecl;
    RTraitTypeDecl* rTraitTypeDecl;

public:
    SmTraitTypeTask(InRefPtr<SmDeclContext> traitDeclContext, STraitTypeDecl* sTraitTypeDecl, RTraitTypeDecl* rTraitTypeDecl);

public: // from ISmPhase4Task
    RDecl* ISmPhase4Task_GetDecl() final;
    SmExpected<void> RunPhase4(SmPhase4Context& context) final;
};


} // namespace
} // namespace Citron

namespace Citron {

SmExpected<void> SmTranslateTraitType(InRefPtr<SmDeclContext> traitDeclContext, STraitTypeDecl* sTraitTypeDecl, RTraitDecl* rTraitDecl, InRefPtr<RFactory> rFactory, SmPhaseManager& phaseManager)
{
    RName name = RName::Normal(sTraitTypeDecl->name);
    auto* rTraitTypeDecl = rFactory->MakeDecl<RTraitTypeDecl>(rTraitDecl, RDeclKey::Normal(name), move(name));

    phaseManager.AddTask<SmTraitTypeTask>(traitDeclContext, sTraitTypeDecl, rTraitTypeDecl);
    return {};
}

SmTraitTypeTask::SmTraitTypeTask(InRefPtr<SmDeclContext> traitDeclContext, STraitTypeDecl* sTraitTypeDecl, RTraitTypeDecl* rTraitTypeDecl)
    : traitDeclContext{traitDeclContext.Share()}, sTraitTypeDecl{sTraitTypeDecl}, rTraitTypeDecl{rTraitTypeDecl}
{
}

RDecl* SmTraitTypeTask::ISmPhase4Task_GetDecl()
{
    return rTraitTypeDecl;
}

SmExpected<void> SmTraitTypeTask::RunPhase4(SmPhase4Context& context)
{
    // TODO: [78] 2026-08-29, trait type requirements에 type parameter가 들어올 수 있게
    SmTypeResolveScope_DeclHeader scope{traitDeclContext.get(), /*typeParams*/{}};

    // traits를 채워 넣어야 한다
    vector<RAppliedDecl<RTraitDecl>> rTraits;
    for (auto* sTrait : sTraitTypeDecl->traits)
    {
        auto e_trait = context.MakeTrait(sTrait, scope);
        RETURN_ON_ERROR(e_trait);

        rTraits.push_back(*e_trait);
    }

    rTraitTypeDecl->Init(move(rTraits));
    return {};
}

} // namespace Citron