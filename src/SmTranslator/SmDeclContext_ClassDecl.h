#pragma once
#include <memory>
#include "SmDeclContext.h"

namespace Citron {

class RClassDecl;


class SmDeclContext_ClassDecl : public SmDeclContext
{
    std::shared_ptr<SmDeclContext> outer;
    RClassDecl* decl;
    RTypeArguments* typeArgs;

public:
    RClassDecl* GetRClassDecl() { return decl; }

protected: // from SmDeclContext
    SmDeclContext* GetOuter() final;
    RDecl* GetDecl() final;

    std::optional<SmTypeRes> ResolveInheritedTypeMember(InRef<RName> name) final;
    std::optional<SmDeclRes> ResolveInheritedMember(InRef<RName> name) final;
};

} // namespace Citron