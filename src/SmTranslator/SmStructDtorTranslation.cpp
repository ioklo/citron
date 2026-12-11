#include "SmStructDtorTranslation.h"
#include "Infra/Ptr.h"

#include "Syntax/Syntaxes.g.h"
#include "RSymbol/RStructDecl.h"
#include "RSymbol/RStructDtorDecl.h"
#include "RSymbol/RFactory.h"

#include "MIR/MFuncBody.h"

#include "CommonTranslation.h"

#include "SmPhaseManager.h"
#include "SmPhase7Context.h"
#include "SmDeclContext_Decl.h"
#include "ISmPhaseTask.h"
#include "ISmPhase4Task.h"
#include "ISmPhase7Task.h"
#include "SmExpected.h"

using namespace std;

namespace Citron {
namespace {

class StructDtorTask
    : public ISmPhaseTask
    , public ISmPhase7Task
{
    SmDeclContextPtr structDeclContext;
    RStructDtorDecl* rStructDtor;
    SStructDtorDecl* sStructDtor;
    RFactoryPtr rFactory;

public:
    StructDtorTask(InRefPtr<SmDeclContext> structDeclContext, RStructDtorDecl* rStructDtor, SStructDtorDecl* sStructDtor, InRefPtr<RFactory> rFactory);
    SmExpected<MFuncBody> RunPhase7(SmPhase7Context& context) final;
};

} // namespace
} // namespace Citron

namespace Citron {

SmExpected<void> SmTranslateStructDtor(InRefPtr<SmDeclContext> structDeclContext, RStructDecl* rStruct, SStructDtorDecl* sStructDtor, InRefPtr<RFactory> rFactory, SmPhaseManager& phaseManager)
{
    auto accessor = MakeStructMemberAccessor(sStructDtor->accessModifier);
    auto* rStructDtor = rFactory->MakeDecl<RStructDtorDecl>(RDeclKey::Dtor(), rStruct, accessor);

    phaseManager.AddTask<StructDtorTask>(structDeclContext, rStructDtor, sStructDtor, rFactory);
    return {};
}

namespace {

StructDtorTask::StructDtorTask(InRefPtr<SmDeclContext> structDeclContext, RStructDtorDecl* rStructDtor, SStructDtorDecl* sStructDtor, InRefPtr<RFactory> rFactory)
    : structDeclContext{structDeclContext.Share()}, rStructDtor{rStructDtor}, sStructDtor{sStructDtor}, rFactory{rFactory.Share()}
{
}

SmExpected<MFuncBody> StructDtorTask::RunPhase7(SmPhase7Context& context)
{
    SmDeclContextPtr declContext = MakePtr<SmDeclContext_Decl<RStructDtorDecl>>(structDeclContext, rStructDtor, rStructDtor->MakeOpenTypeArgs(*rFactory));
    return context.Translate(declContext, rStructDtor, /*bSeqFunc*/false, sStructDtor->body);
}

} // namespace
} // namespace Citron