// @public
#pragma once

#include "RSymbol/RDecl.h"
#include "RSymbol/RDeclKey.h"

namespace Citron {

class RType;
class RStructDecl;
class RFactory;

class RStructVarDecl final : public RDecl
{
    struct LazyInit
    {
        RType* declType;
        size_t index;
    };

    RDeclKey key;
    RStructDecl* structDecl;
    RStructMemberAccessor accessor;
    bool bStatic;
    RName name;

    std::optional<LazyInit> o_lazyInit;

public:
    RSYMBOL_API RStructVarDecl(RDeclKey&& key, RStructDecl* _struct, RStructMemberAccessor accessor, bool bStatic, RName&& name);
    RSYMBOL_API void Init(RType* declType, size_t index);

    RStructDecl* GetStructDecl() { return structDecl; }
    bool IsStatic() { return bStatic; }
    RType* GetUnboundDeclType() { assert(o_lazyInit); return o_lazyInit->declType; }
    RName& GetName() { return name; }
    size_t GetIndex() { assert(o_lazyInit); return o_lazyInit->index; }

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
