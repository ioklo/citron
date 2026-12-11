#include "SmPhase4Context.h"
#include "Infra/Expected.h"
#include "Logging/Diag.h"
#include "Syntax/Syntax.h"
#include "RSymbol/RTypes.h"
#include "RSymbol/RFactory.h"
#include "RSymbol/RDecl.h"
#include "RSymbol/RTypeParam.h"
#include "CommonTranslation.h"
#include "SmTypeResolveScope.h"
#include "SmTypeTranslation.h"
#include "SmTypeTranslationContexts.h"
#include "ISmPhase4Task.h"

using namespace std;

namespace Citron {

SmPhase4Context SmPhase4Context::Make(span<ISmPhase4Task*> tasks, InRefPtr<RFactory> rFactory)
{
    unordered_map<RDecl*, SmPhase4TaskInfo> taskInfos;

    for (auto* task : tasks)
    {
        auto* rDecl = task->ISmPhase4Task_GetDecl();
        taskInfos.emplace(rDecl, SmPhase4TaskInfo{task, SmPhase4TaskState::NotVisited});
    }

    return SmPhase4Context{move(taskInfos), rFactory};
};

SmPhase4Context::SmPhase4Context(unordered_map<RDecl*, SmPhase4TaskInfo>&& taskInfos, InRefPtr<RFactory> rFactory)
    : taskInfos{move(taskInfos)}, rFactory{rFactory.Share()}
{
}

SmExpected<void> SmPhase4Context::EnsureCompletePhase4(RDecl* rDecl)
{
    auto i = taskInfos.find(rDecl);

    // rDecl이 없다면 내부 모듈이 아니란 뜻이고, 모든 Phase가 다 완료 되었다고 봐도 될 것이다
    if (i == taskInfos.end()) return {};

    switch (i->second.state)
    {
    case SmPhase4TaskState::NotVisited:
    {
        i->second.state = SmPhase4TaskState::Visiting;
        auto e_result = i->second.task->RunPhase4(*this);
        RETURN_ON_ERROR(e_result);
        assert(i->second.state == SmPhase4TaskState::Visiting);
        i->second.state = SmPhase4TaskState::Visited;
        break;
    }

    case SmPhase4TaskState::Visiting:
        assert(false);
        return Error<Error_Internal_PhaseCircularDependencyDetected>();

    case SmPhase4TaskState::Visited: // do nothing
        break;
    }

    return {};
}

SmExpected<RFuncReturn> SmPhase4Context::MakeFuncReturn(SFuncReturn& funcRet, RDecl* decl, std::span<RTypeParam*> typeParams, SmTypeResolveScope scope)
{
    SmTypeTranslationContexts contexts{scope, rFactory.get()};
    return Citron::MakeFuncReturn(funcRet, decl, typeParams, contexts);
}

SmExpected<tuple<vector<RFuncParameter>, bool>> SmPhase4Context::MakeFuncParameters(span<SFuncParam> sParams, SmTypeResolveScope scope)
{
    SmTypeTranslationContexts contexts{scope, rFactory.get()};
    return Citron::MakeFuncParameters(sParams, contexts);
}

SmExpected<RAppliedDecl<RTraitDecl>> SmPhase4Context::MakeTrait(STypeExp* sTypeExp, SmTypeResolveScope scope)
{
    SmTypeTranslationContexts contexts{scope, rFactory.get()};
    return TranslateSTypeExpToRTrait(sTypeExp, contexts);
}

SmPhase4TaskState SmPhase4Context::InternalGetState(RDecl* decl)
{
    auto i = taskInfos.find(decl);
    assert(i != taskInfos.end());
    return i->second.state;
}

void SmPhase4Context::InternalSetVisiting(RDecl* decl)
{
    auto i = taskInfos.find(decl);
    assert(i != taskInfos.end());
    assert(i->second.state == SmPhase4TaskState::NotVisited);

    i->second.state = SmPhase4TaskState::Visiting;
}

void SmPhase4Context::InternalSetVisited(RDecl* decl)
{
    auto i = taskInfos.find(decl);
    assert(i != taskInfos.end());
    assert(i->second.state == SmPhase4TaskState::Visiting);

    i->second.state = SmPhase4TaskState::Visited;
}

}