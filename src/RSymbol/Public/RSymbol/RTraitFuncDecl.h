// @public
#pragma once
#include "RSymbol/RSymbolConfig.h"
#include "RSymbol/RDecl.h"
#include "RSymbol/RFuncReturn.h"
#include "RSymbol/RFuncParameter.h"
#include "RSymbol/RGenericsComponent.h"
#include "RSymbol/RDeclKey.h"

namespace Citron {

class RTraitDecl;

class RTraitFuncDecl : public RDecl
{
    struct LazyInit
    {
        RDeclKey key;
        RFuncReturn funcReturn;
        std::vector<RFuncParameter> funcParameters;
        bool bLastParamVariadic;
    };

    std::optional<LazyInit> o_lazyInit;
    RTraitDecl* trait;
    bool bStatic;
    RName name;

    RGenericsComponent genericsComp;

public:
    RSYMBOL_API RTraitFuncDecl(RTraitDecl* trait, bool bStatic, RName&& name);
    RSYMBOL_API void InitTypeParams(std::vector<RTypeParam*>&& typeParams);
    RSYMBOL_API void Init(RDeclKey&& key, RFuncReturn&& funcReturn, std::vector<RFuncParameter>&& funcParameters, bool bLastParamVariadic);

    RTraitDecl* GetTrait() { return trait; }
    std::span<RTypeParam*> GetTypeParams() { return genericsComp.GetTypeParams(); }
    RFuncReturn GetUnboundFuncReturn() { return o_lazyInit->funcReturn; }
    std::span<RFuncParameter> GetUnboundFuncParams() { return o_lazyInit->funcParameters; }

public: // from RDecl
    RSYMBOL_API RDeclKey& GetDeclKey() final;
    RSYMBOL_API RDecl* GetOuter() final;
    RSYMBOL_API RName* TryGetName() final;
    RSYMBOL_API size_t GetTypeParamCount() final;
    RSYMBOL_API RTypeParam* GetTypeParam(size_t index) final;
    RSYMBOL_API RTypeParam* GetTypeParam(InRef<RName> name) final;
    RSYMBOL_API RTypeDecl* GetTypeMember(InRef<RName> name) final;
    RSYMBOL_API std::optional<RMember> GetMember(InRef<RName> name) final;
};

} // namespace Citron