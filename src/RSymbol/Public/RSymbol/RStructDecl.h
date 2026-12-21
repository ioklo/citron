// @public
#pragma once
#include "RSymbol/RSymbolConfig.h"
#include <memory>

#include "Infra/Ref.h"
#include "Infra/RefPtr.h"
#include "RSymbol/RTypeDeclOuter.h"
#include "RSymbol/RGenericsComponent.h"
#include "RSymbol/RTypeDeclContainerComponent.h"
#include "RSymbol/RImplTraitDeclContainerComponent.h"
#include "RSymbol/RFuncDeclContainerComponent.h"
#include "RSymbol/RDecl.h"
#include "RSymbol/RTypeDecl.h"
#include "RSymbol/RStructFuncDecl.h"
#include "RSymbol/RDeclKey.h"
#include "RSymbol/RAppliedDecl.h"

namespace Citron {

class RTypeArguments;
using RFactoryPtr = std::shared_ptr<class RFactory>;

class RTraitDecl;
class RStructCtorDecl;
class RStructDtorDecl;
class RStructFuncDecl;
class RStructVarDecl;

struct NStructInfo;

class RStructDecl final : public RDecl, public RTypeDecl
{
    RDeclKey key;
    RTypeDeclOuter outer; // owner with accessor
    RName name;
    RFactoryPtr rFactory;

    std::vector<RStructCtorDecl*> ctors{};
    RStructDtorDecl* dtor{nullptr};
    int trivialCtorIndex{-1}; // can be -1

    std::vector<RStructVarDecl*> vars{};
    std::optional<std::vector<RAppliedDecl<RTraitDecl>>> o_traits{};
    std::unordered_map<RName, RStructVarDecl*> varsMap{};
    NStructInfo* structInfo{nullptr};

    RGenericsComponent genericsComp{};
    RTypeDeclContainerComponent typeDeclContainerComp{};
    RImplTraitDeclContainerComponent implTraitDeclContainerComp{};
    RFuncDeclContainerComponent<RStructFuncDecl, RMember_StructFuncs> funcDeclContainerComp{};

public:
    RSYMBOL_API RStructDecl(RDeclKey&& key, RTypeDeclOuter outer, RName&& name, InRefPtr<RFactory> rFactory);
    void InitTypeParams(std::vector<RTypeParam*>&& typeParams) { return genericsComp.InitTypeParams(std::move(typeParams)); }
    RSYMBOL_API void InitTraits(std::vector<RAppliedDecl<RTraitDecl>>&& traits);

    void AddType(RTypeDecl* typeDecl) { typeDeclContainerComp.AddType(typeDecl); }
    void AddImplTrait(RImplTraitDecl* implTrait) { implTraitDeclContainerComp.AddImplTrait(implTrait); }
    RSYMBOL_API void AddCtor(RStructCtorDecl* decl);
    RSYMBOL_API void AddDtor(RStructDtorDecl* decl);
    RSYMBOL_API void AddFunc(RStructFuncDecl* decl) { funcDeclContainerComp.AddFunc(decl); }
    RSYMBOL_API void AddVar(RStructVarDecl* decl);

    NStructInfo* GetNStructInfo() { return structInfo; }
    RSYMBOL_API std::span<RTypeParam*> GetTypeParams() { return genericsComp.GetTypeParams(); }

    std::span<RStructCtorDecl*> GetUnboundCtors() { return ctors; }
    std::span<RStructVarDecl*> GetUnboundVars() { return vars; }
    size_t GetVarCount() { return vars.size(); }
    RSYMBOL_API RStructVarDecl* GetUnboundVar(InRef<RName> name);
    RStructCtorDecl* GetUnboundTrivialCtor() { return trivialCtorIndex == -1 ? nullptr : ctors[trivialCtorIndex]; }
    RSYMBOL_API RStructCtorDecl* GetUnboundCopyCtor();

    std::span<RAppliedDecl<RTraitDecl>> GetTraits() { return *o_traits;}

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

