#include "SmDeclContext_ClassDecl.h"
#include "Infra/Expected.h"
#include "RSymbol/RClassDecl.h"
#include "RSymbol/RTypes.h"
#include "RSymbol/RTypeArguments.h"
#include "SmTypeRes.h"
#include "SmDeclRes.h"
#include "ISmTypeResolverDelegate.h"

using namespace std;

namespace Citron {

namespace {

SmExpected<optional<SmTypeRes>> ResolveBaseClassTypeMember(RAppliedDecl<RClassDecl> baseClass, InRef<RName> name, ISmTypeResolverDelegate* delegate)
{
    if (delegate)
    {
        auto e_result = delegate->EnsureTypeMemberReady(baseClass.decl);
        RETURN_ON_ERROR(e_result);
    }

    if (auto* baseTypeMember = baseClass.decl->GetTypeMember(name))
        return ToSmTypeRes(baseClass.typeArgs, baseTypeMember);

    // base's base
    if (auto o_unboundBaseClass = baseClass.decl->GetUnboundBaseClass())
    {
        auto* baseClassTypeArgs = o_unboundBaseClass->typeArgs->Apply(baseClass.typeArgs);
        return ResolveBaseClassTypeMember({o_unboundBaseClass->decl, baseClassTypeArgs}, name, delegate);
    }

    return nullopt;
}

optional<SmDeclRes> ResolveBaseClassMember(RAppliedDecl<RClassDecl> baseClass, InRef<RName> name)
{
    if (auto o_member = baseClass.decl->GetMember(name))
        return ToSmDeclRes(baseClass.typeArgs, *o_member);

    // base's base
    if (auto o_unboundBaseClass = baseClass.decl->GetUnboundBaseClass())
    {
        auto* baseClassTypeArgs = o_unboundBaseClass->typeArgs->Apply(baseClass.typeArgs);
        return ResolveBaseClassMember({o_unboundBaseClass->decl, baseClassTypeArgs}, name);
    }

    return nullopt;
}

}

SmDeclContext* SmDeclContext_ClassDecl::GetOuter()
{
    return outer.get();
}

RDecl* SmDeclContext_ClassDecl::GetDecl()
{
    return decl;
}

optional<SmTypeRes> ResolveInhertiedTypeMember(RAppliedDecl<RClassDecl> appliedDecl, InRef<RName> name, ISmTypeResolverEventHandler* eventHandler)
{
    // baseClass가 있다면
    if (auto o_unboundBaseClass = decl->GetUnboundBaseClass())
    {
        auto* baseClassTypeArgs = o_unboundBaseClass->typeArgs->Apply(typeArgs);
        return ResolveBaseClassTypeMember({o_unboundBaseClass->decl, baseClassTypeArgs}, name, eventHandler);
    }

    return nullopt;
}

optional<SmTypeRes> SmDeclContext_ClassDecl::ResolveInheritedTypeMember(InRef<RName> name)
{
    // baseClass가 있다면
    if (auto o_unboundBaseClass = decl->GetUnboundBaseClass())
    {
        auto* baseClassTypeArgs = o_unboundBaseClass->typeArgs->Apply(typeArgs);
        return ResolveBaseClassTypeMember({o_unboundBaseClass->decl, baseClassTypeArgs}, name);
    }

    return nullopt;
}

optional<SmDeclRes> SmDeclContext_ClassDecl::ResolveInheritedMember(InRef<RName> name)
{
    if (auto o_unboundBaseClass = decl->GetUnboundBaseClass())
    {
        auto* baseClassTypeArgs = o_unboundBaseClass->typeArgs->Apply(typeArgs);
        return ResolveBaseClassMember({o_unboundBaseClass->decl, baseClassTypeArgs}, name);
    }

    return nullopt;
}

} // namespace Citron