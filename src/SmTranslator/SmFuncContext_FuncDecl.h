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

    bool CanAccess(RDecl* target) override;
    std::optional<SmTypeRes> ResolveTypeIdentifier(InRef<RName> name) override;
    SmExpected<std::optional<SmBodyRes>> ResolveIdentifier(InRef<RName> name) override;

    RFuncReturn GetUnboundFuncReturn() override;
    void SetOpenFuncReturn(RType* retType) override;

    RTypeArguments* MakeOpenTypeArgs() override;

    bool IsSeqFunc() override;
    MLoc_This* MakeThisLoc() override;
};

} // namespace Citron