#include "SmStructVarTranslation.h"
#include <vector>

#include "Infra/Expected.h"
#include "Syntax/Syntax.h"
#include "RSymbol/RStructDecl.h"
#include "RSymbol/RStructVarDecl.h"
#include "RSymbol/RFactory.h"

#include "SmPhase4Context.h"
#include "CommonTranslation.h"
#include "SmPhaseManager.h"
#include "SmTypeTranslation.h"
#include "SmTypeResolveScope.h"
#include "SmTypeTranslationContexts.h"
#include "ISmPhaseTask.h"
#include "ISmPhase4Task.h"

using namespace std;

namespace Citron {

using SmDeclContextPtr = shared_ptr<class SmDeclContext>;

namespace {

class StructVarTask
    : public ISmPhaseTask
    , public ISmPhase4Task
{
    SmDeclContextPtr structDeclContext;
    RStructVarDecl* rStructVarDecl;
    SStructVarDecl* sStructVarDecl;
    RFactoryPtr rFactory;

public:
    StructVarTask(InRefPtr<SmDeclContext> structDeclContext, RStructVarDecl* rStructVarDecl, SStructVarDecl* sStructVarDecl, InRefPtr<RFactory> rFactory)
        : structDeclContext{structDeclContext.Share()}, rStructVarDecl{rStructVarDecl}, sStructVarDecl{sStructVarDecl}, rFactory{rFactory.Share()}
    {
    }

public:
    RDecl* ISmPhase4Task_GetDecl() final;
    SmExpected<void> RunPhase4(SmPhase4Context& context) final;
};

} // namespace
} // namespace Citron

namespace Citron {

SmExpected<void> SmTranslateStructVar(InRefPtr<SmDeclContext> structDeclContext, RStructDecl* rStructDecl, SStructVarDecl* sStructVarDecl, InRefPtr<RFactory> rFactory, SmPhaseManager& phaseManager)
{
    // var는 한번에 여러개를 만들 수 있기 때문에, syntax하나가 여러 task를 등록하는 방식으로 간다

    auto accessor = MakeStructMemberAccessor(sStructVarDecl->accessModifier);
    bool bStatic = false; // TODO: bStatic 지원

    for (auto& varName : sStructVarDecl->varNames)
    {
        auto* rStructVarDecl = rFactory->MakeDecl<RStructVarDecl>(RDeclKey::Normal(RName::Normal(varName)), rStructDecl, accessor, bStatic, RName::Normal(varName));
        phaseManager.AddTask<StructVarTask>(structDeclContext, rStructVarDecl, sStructVarDecl, rFactory);
    }

    return {};
}

namespace {

RDecl* StructVarTask::ISmPhase4Task_GetDecl()
{
    return rStructVarDecl;
}

SmExpected<void> StructVarTask::RunPhase4(SmPhase4Context& context)
{
    SmTypeTranslationContexts contexts{SmTypeResolveScope_DeclContext{structDeclContext.get()}, rFactory.get()};
    auto e_declType = TranslateSTypeExpToRType(sStructVarDecl->varType, contexts);
    RETURN_ON_ERROR(e_declType);

    auto* rStructDecl = rStructVarDecl->GetStructDecl();
    rStructVarDecl->Init(*e_declType, rStructDecl->GetVarCount());
    rStructDecl->AddVar(rStructVarDecl);
    return {};
}

} // namespace
} // namespace Citron
