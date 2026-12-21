// @public
#pragma once
#include "RSymbol/RSymbolConfig.h"
#include <vector>
#include "RSymbol/RDecl.h"
#include "RSymbol/RGenericsComponent.h"
#include "RSymbol/RDeclKey.h"
#include "RSymbol/RAppliedDecl.h"

namespace Citron {

class RTraitDecl;
class RTypeArguments;
class RImplTraitMemberDecl;
class RTypeParam;
class RStructDecl;

// RImplTrait의 outer는 무엇인가? impl할 대상을 따라가게 된다
class RImplTraitDecl final : public RDecl
{
    struct LazyInit
    {
        RDeclKey key;
        RAppliedDecl<RStructDecl> target; // outer는 target의 outer를 리턴하면 된다. 일단 struct, extension인데, 특징적인 뭔가가 있는 경우 RImplTraitDeclOuter를 만들자
        RAppliedDecl<RTraitDecl> appliedTraitDecl;
    };

    RDecl* outerDecl;

    // target의 typeArgs는 이 decl의 typeParam으로 구성된다
    // TODO: [70] 2026-07-15, struct 이외에 class, enum에도 impl 넣기
    std::optional<LazyInit> o_lazyInit{};
    std::vector<RImplTraitMemberDecl> members{};
    RGenericsComponent genericsComp{};

public:
    RSYMBOL_API RImplTraitDecl(RDecl* outerDecl);
    RSYMBOL_API void InitTypeParams(std::vector<RTypeParam*>&& typeParams);
    RSYMBOL_API void Init(RDeclKey&& key, RAppliedDecl<RStructDecl>&& target, RAppliedDecl<RTraitDecl> appliedTraitDecl);
    RSYMBOL_API void AddMember(RImplTraitMemberDecl&& decl);
    RAppliedDecl<RStructDecl>& GetTarget() { return o_lazyInit->target; }
    RAppliedDecl<RTraitDecl>& GetTrait() { return o_lazyInit->appliedTraitDecl; } 
    RSYMBOL_API std::span<RImplTraitMemberDecl> GetMembers();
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
