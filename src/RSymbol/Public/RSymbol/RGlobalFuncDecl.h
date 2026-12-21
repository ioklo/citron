// @public
#pragma once
#include "RSymbol/RSymbolConfig.h"

#include "Infra/Ref.h"
#include "RSymbol/RFuncParameter.h"
#include "RSymbol/RCommonFuncDeclComponent.h"
#include "RSymbol/RGenericsComponent.h"
#include "RSymbol/RDecl.h"
#include "RSymbol/ImplRFuncDeclUsingCommonComponents.h"
#include "RSymbol/RDeclKey.h"

namespace Citron {

class EGlobalFuncDecl;

class RType;
class RFactory;
class RTypeParam;
class RTypeArguments;
class RFuncReturn;
class RNamespace;
enum class RNamespaceMemberAccessor;

class RGlobalFuncDecl final : public RDecl, public ImplRFuncDeclUsingCommonComponents<RGlobalFuncDecl>
{
    std::optional<RDeclKey> o_key;
    RNamespace* outer;
    RNamespaceMemberAccessor accessor;
    RName name;

    RCommonFuncDeclComponent commonFuncDeclComp;
    RGenericsComponent genericsComp;

public:
    RSYMBOL_API RGlobalFuncDecl(RNamespace* outer, RNamespaceMemberAccessor accessor, RName&& name, bool bSeqFunc);
    RSYMBOL_API void InitTypeParams(std::vector<RTypeParam*>&& typeParams);
    RSYMBOL_API void Init(RDeclKey&& key, RFuncReturn&& funcRet, std::vector<RFuncParameter>&& funcParameters, bool bLastParameterVariadic);
    bool IsSeqFunc() { return commonFuncDeclComp.IsSeqFunc(); }
    std::span<RTypeParam*> GetTypeParams() { return genericsComp.GetTypeParams(); }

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