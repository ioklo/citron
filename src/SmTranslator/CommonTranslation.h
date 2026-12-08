#pragma once

#include <vector>
#include <span>
#include <optional>
#include "Infra/RefPtr.h"
#include "Syntax/Syntax.h"
#include "RSymbol/RFactory.h"
#include "SmExpected.h"

namespace Citron {

enum class RAccessor;
class RTypeParam;
class RDecl;
class RTypeDeclOuter;
class RFuncReturn;
struct RFuncParameter;
class RFactory;
struct SmTypeTranslationContexts;


enum class RNamespaceMemberAccessor;
enum class RStructMemberAccessor;
enum class RClassMemberAccessor;

// RAccessor MakeAccessor(std::optional<SAccessModifier> modifier, AccessorContext context);
RNamespaceMemberAccessor MakeNamespaceMemberAccessor(std::optional<SAccessModifier> modifier);
RStructMemberAccessor MakeStructMemberAccessor(std::optional<SAccessModifier> modifier);
RClassMemberAccessor MakeClassMemberAccessor(std::optional<SAccessModifier> modifier);

std::vector<RTypeParam*> MakeTypeParams(size_t baseIndex, RDecl* rDecl, std::span<STypeParam> sTypeParams, InRefPtr<RFactory> rFactory);

SmExpected<RFuncReturn> MakeFuncReturn(SFuncReturn& funcRet, RDecl* decl, std::span<RTypeParam*> typeParams, SmTypeTranslationContexts& contexts);

SmExpected<std::tuple<std::vector<RFuncParameter>, bool>> MakeFuncParameters(std::span<SFuncParam> sParams, SmTypeTranslationContexts& contexts);

template<typename TRDecl>
concept InitializeWithTypeParams = requires(TRDecl* rDecl, std::vector<RTypeParam*>&& typeParams) {
    rDecl->InitTypeParams(std::move(typeParams));
};

template<typename TRDecl, typename... TArgs> requires InitializeWithTypeParams<TRDecl>
TRDecl* MakeRDeclWithTypeParams(size_t outerTypeParamCount, std::span<STypeParam> sTypeParams, InRefPtr<RFactory> rFactory, TArgs&&... args)
{
    auto* rDecl = rFactory->MakeDecl<TRDecl>(std::forward<TArgs>(args)...);
    auto typeParams = MakeTypeParams(outerTypeParamCount, rDecl, sTypeParams, rFactory);
    rDecl->InitTypeParams(std::move(typeParams));
    return rDecl;
}


} // namespace Citron