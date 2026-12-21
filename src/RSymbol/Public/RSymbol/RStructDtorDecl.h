// @public
#pragma once
#include "RSymbol/RSymbolConfig.h"
#include "RSymbol/RDecl.h"
#include "RSymbol/ImplRFuncDeclUsingCommonComponents.h"
#include "RSymbol/RCommonFuncDeclComponent.h"
#include "RSymbol/RDeclKey.h"

namespace Citron {

class RStructDecl;
enum class RStructMemberAccessor;

class RStructDtorDecl final : public RDecl, public ImplRFuncDeclUsingCommonComponents<RStructDtorDecl>
{
    RDeclKey key;
    RStructDecl* structDecl;
    RStructMemberAccessor accessor;
    
    RCommonFuncDeclComponent commonFuncDeclComp;

public:
    RSYMBOL_API RStructDtorDecl(RDeclKey&& key, RStructDecl* structDecl, RStructMemberAccessor accessor);
    RStructDecl* GetStructDecl() { return structDecl; }
    RStructMemberAccessor GetAccessor() { return accessor; }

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