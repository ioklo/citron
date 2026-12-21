// @public
#pragma once
#include "RSymbol/RSymbolConfig.h"
#include "RSymbol/RDecl.h"
#include "RSymbol/RDeclKey.h"

namespace Citron {

class RType;
class RClassDecl;
class RTypeArguments;

class RClassVarDecl final : public RDecl
{
    RDeclKey key;
    RClassDecl* _class;

    RClassMemberAccessor accessor;
    bool bStatic;
    RType* declType;
    RName name;

public:
    RSYMBOL_API RClassVarDecl(RDeclKey&& key, RClassDecl* _class, RClassMemberAccessor accessor, bool bStatic, RType* declType, RName&& name);

    RType* GetUnboundDeclType() { return declType; }
    bool IsStatic() { return bStatic; }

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
