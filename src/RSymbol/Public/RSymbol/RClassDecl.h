// @public
#pragma once
#include "RSymbol/RSymbolConfig.h"
#include <vector>
#include <memory>
#include <unordered_map>
#include "Infra/Ref.h"
#include "Infra/RefPtr.h"
#include "RSymbol/RNames.h"
#include "RSymbol/RDecl.h"
#include "RSymbol/RTypeDecl.h"
#include "RSymbol/RTypeDeclOuter.h"
#include "RSymbol/RGenericsComponent.h"
#include "RSymbol/RTypeDeclContainerComponent.h"
#include "RSymbol/RImplTraitDeclContainerComponent.h"
#include "RSymbol/RFuncDeclContainerComponent.h"
#include "RSymbol/RClassFuncDecl.h"
#include "RSymbol/RDeclKey.h"
#include "RSymbol/RAppliedDecl.h"

namespace Citron {

class RTypeArguments;
class RType_Class;
class RType_Interface;
using RFactoryPtr = std::shared_ptr<class RFactory>;

class RClassDecl final : public RDecl, public RTypeDecl
{
    struct BaseTypes
    {
        std::optional<RAppliedDecl<RClassDecl>> o_baseClass;
        std::vector<RAppliedDecl<RInterfaceDecl>> interfaces;
    };

    RDeclKey key;
    RTypeDeclOuter outer;
    RName name;    

    int trivialCtorIndex; // can be -1
    std::vector<RClassCtorDecl*> ctors;
    std::vector<RClassVarDecl*> vars;
    std::optional<BaseTypes> o_baseTypes;
    std::unordered_map<RName, RClassVarDecl*> varsMap;

    RGenericsComponent genericsComp;
    RTypeDeclContainerComponent typeDeclContainerComp;
    RImplTraitDeclContainerComponent implTraitDeclContainerComp;
    RFuncDeclContainerComponent<RClassFuncDecl, RMember_ClassFuncs> funcDeclContainerComp;
    RFactoryPtr rFactory;

public:
    RSYMBOL_API RClassDecl(RDeclKey&& key, RTypeDeclOuter outer, RName&& name, InRefPtr<RFactory> rFactory);
    void InitTypeParams(std::vector<RTypeParam*>&& typeParams) { return genericsComp.InitTypeParams(std::move(typeParams)); }

    RSYMBOL_API std::optional<RAppliedDecl<RClassDecl>> GetUnboundBaseClass();
    RSYMBOL_API RClassVarDecl* GetUnboundVar(InRef<RName> name);
    RSYMBOL_API void AddType(RTypeDecl* typeDecl) { typeDeclContainerComp.AddType(typeDecl); }
    void AddImplTrait(RImplTraitDecl* implTrait) { implTraitDeclContainerComp.AddImplTrait(implTrait); }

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