// @public
#pragma once
#include "RSymbol/RSymbolConfig.h"
#include "Infra/Ref.h"
#include "Infra/RefPtr.h"
#include "RSymbol/RDecl.h"
#include "RSymbol/RTypeDecl.h"
#include "RSymbol/RTypeDeclOuter.h"
#include "RSymbol/RGenericsComponent.h"
#include "RSymbol/RFactory.h"

namespace Citron {

class RInterfaceDecl final : public RDecl, public RTypeDecl
{
    RTypeDeclOuter outer;
    RName name;
    RGenericsComponent genericsComp;
    RFactoryPtr rFactory;

public:
    RSYMBOL_API RInterfaceDecl(RTypeDeclOuter outer, RName&& name, InRefPtr<RFactory> rFactory);
    void InitTypeParams(std::vector<RTypeParam*>&& typeParams) { genericsComp.InitTypeParams(std::move(typeParams)); }

public: // from RDecl
    RSYMBOL_API RDeclKey& GetDeclKey() final;
    RSYMBOL_API RDecl* GetOuter() final;
    RSYMBOL_API RName* TryGetName() final;
    RSYMBOL_API size_t GetTypeParamCount() final;
    RSYMBOL_API RTypeParam* GetTypeParam(size_t index) final;
    RSYMBOL_API RTypeParam* GetTypeParam(InRef<RName> name) final;
    RSYMBOL_API RTypeDecl* GetTypeMember(InRef<RName> name) final;
    RSYMBOL_API std::optional<RMember> GetMember(InRef<RName> name) final;

public: // from RTypeDecl
    RSYMBOL_API RDecl* RTypeDecl_GetDecl() final;
    RSYMBOL_API void Accept(RTypeDeclVisitor& visitor) final;
};

} // namespace Citron

