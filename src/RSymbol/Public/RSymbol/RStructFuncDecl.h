// @public
#pragma once
#include <optional>
#include "RSymbol/RDecl.h"
#include "RSymbol/ImplRFuncDeclUsingCommonComponents.h"
#include "RSymbol/RGenericsComponent.h"
#include "RSymbol/RCommonFuncDeclComponent.h"
#include "RSymbol/RDeclKey.h"

namespace Citron {

class RType;
class RFactory;
class RStructDecl;

class RStructFuncDecl final : public RDecl, public ImplRFuncDeclUsingCommonComponents<RStructFuncDecl>
{
    std::optional<RDeclKey> o_key;
    RStructDecl* _struct;
    RStructMemberAccessor accessor;

    RName name;
    RGenericsComponent genericsComp;
    RCommonFuncDeclComponent commonFuncDeclComp;

public:
    RSYMBOL_API RStructFuncDecl(RStructDecl* _struct, RStructMemberAccessor accessor, RName&& name, bool bSeqFunc);
    RSYMBOL_API void InitTypeParams(std::vector<RTypeParam*>&& typeParams);
    RSYMBOL_API void Init(RDeclKey&& key, RThisKind&& thisKind, RFuncReturn&& funcRet, std::vector<RFuncParameter>&& funcParameters, bool bLastParameterVariadic);
    bool IsSeqFunc() { return commonFuncDeclComp.IsSeqFunc(); }
    RStructDecl* GetStruct() { return _struct; }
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
