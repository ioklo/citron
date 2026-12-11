#pragma once
#include <memory>
#include <optional>
#include "SmFuncContext.h"
#include "Infra/Ref.h"
#include "Infra/RefPtr.h"
#include "SmExpected.h"

namespace Citron {

class RFuncDecl;
using RFactoryPtr = std::shared_ptr<class RFactory>;
using MFactoryPtr = std::shared_ptr<class MFactory>;
using SmDeclContextPtr = std::shared_ptr<class SmDeclContext>;

// FuncDecl인 경우
class SmFuncContext_FuncDecl : public SmFuncContext
{
    SmDeclContextPtr funcDeclContext;

    RFuncDecl* rFuncDecl;
    bool bSeqFunc;
    RFactoryPtr rFactory;
    MFactoryPtr mFactory;

public:
    SmFuncContext_FuncDecl(InRefPtr<SmDeclContext> funcDeclContext, RFuncDecl* rFuncDecl, bool bSeqFunc, InRefPtr<RFactory> rFactory, InRefPtr<MFactory> mFactory);

public: // from SmFuncContext
    void BeginTransaction_FuncContext() override { }
    void CommitTransaction_FuncContext() override { }
    void RollbackTransaction_FuncContext() override { }

    bool CanAccess(RDecl* target) final;
    std::optional<SmTypeRes> ResolveTypeIdentifier(InRef<RName> name) final;
    SmExpected<std::optional<SmBodyRes>> ResolveIdentifier(InRef<RName> name) final;

    RFuncReturn GetUnboundFuncReturn() final;
    void SetOpenFuncReturn(RType* retType) final;

    RTypeArguments* MakeOpenTypeArgs() final;

    bool IsSeqFunc() final;
    MLoc_This* MakeThisLoc() final;
};

} // namespace Citron