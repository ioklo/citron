#pragma once

#include <vector>
#include <span>
#include <tuple>
#include <unordered_map>
#include <functional>
#include "Infra/RefPtr.h"
#include "Syntax/Syntax.h"
#include "RSymbol/RFactory.h"
#include "RSymbol/RFuncReturn.h"
#include "SmExpected.h"

namespace Citron {

struct RFuncParameter;
class RType;
class RDecl;
using RFactoryPtr = std::shared_ptr<RFactory>;
class SmPhase7Context;
class SmTypeResolveScope;
class ISmPhase4Task;

enum class SmPhase4TaskState
{
    NotVisited,
    Visiting,
    Visited
};

struct SmPhase4TaskInfo
{
    ISmPhase4Task* task;
    SmPhase4TaskState state;
};

class SmPhase4Context
{
    std::unordered_map<RDecl*, SmPhase4TaskInfo> taskInfos;
    RFactoryPtr rFactory;

public:
    static SmPhase4Context Make(std::span<ISmPhase4Task*> tasks, InRefPtr<RFactory> rFactory);

private:
    SmPhase4Context(std::unordered_map<RDecl*, SmPhase4TaskInfo>&& taskInfos, InRefPtr<RFactory> rFactory);

public:
    SmExpected<void> EnsureCompletePhase4(RDecl* rDecl);

    template<typename TRDecl, typename... TArgs> requires std::derived_from<TRDecl, RDecl>
    TRDecl* MakeRDecl(TArgs&&... args)
    {
        return rFactory->MakeDecl<TRDecl>(std::forward<TArgs>(args)...);
    }
    
    SmExpected<RFuncReturn> MakeFuncReturn(SFuncReturn& funcRet, RDecl* funcDecl, std::span<RTypeParam*> typeParams, SmTypeResolveScope scope);
    SmExpected<std::tuple<std::vector<RFuncParameter>, bool>> MakeFuncParameters(std::span<SFuncParam> sParams, SmTypeResolveScope scope);

    SmExpected<RAppliedDecl<RTraitDecl>> MakeTrait(STypeExp* sTypeExp, SmTypeResolveScope scope);

public: // internals
    SmPhase4TaskState InternalGetState(RDecl* decl);
    void InternalSetVisiting(RDecl* decl);
    void InternalSetVisited(RDecl* decl);
};

} // namespace Citron