#include "RCommonFuncDeclComponent.h"

#include <cassert>

#include "Infra/Variants.h"
#include "RTypes.h"

#include "RLambdaDecl.h"
#include "RTypeParam.h"

using namespace std;

namespace Citron
{

RCommonFuncDeclComponent::RCommonFuncDeclComponent(bool bSeqFunc)
    : bSeqFunc{bSeqFunc}
{
}

void RCommonFuncDeclComponent::InitFuncSignature(RFuncReturn&& funcRet, RThisKind&& thisKind, vector<RFuncParameter>&& funcParameters, bool bLastParameterVariadic)
{
    o_lazyInit.emplace(move(funcRet), move(thisKind), move(funcParameters), bLastParameterVariadic);
}

RCommonFuncDeclComponent::~RCommonFuncDeclComponent() = default;

RThisKind RCommonFuncDeclComponent::GetThisKind()
{
    assert(o_lazyInit);
    return o_lazyInit->thisKind;
}

size_t RCommonFuncDeclComponent::GetParamCount()
{
    assert(o_lazyInit);
    return o_lazyInit->funcParameters.size();
}

RFuncReturn RCommonFuncDeclComponent::GetUnboundFuncReturn()
{
    assert(o_lazyInit);
    return o_lazyInit->funcReturn;
}

RType* RCommonFuncDeclComponent::GetReturnType(RTypeArguments* typeArgs)
{
    assert(o_lazyInit);
    return o_lazyInit->funcReturn.Visit([typeArgs](auto& funcReturn) -> RType*{
        using T = remove_cvref_t<decltype(funcReturn)>;
        if constexpr (same_as<T, RFuncReturn_None>) return nullptr;
        else if constexpr (same_as<T, RFuncReturn_Normal>) return funcReturn.type->Apply(typeArgs);
        else if constexpr (same_as<T, RFuncReturn_NotSet>) return nullptr;
        else static_assert(false);
    });
}

RFuncReturn RCommonFuncDeclComponent::GetFuncReturn(RTypeArguments* typeArgs)
{
    assert(o_lazyInit);

    return o_lazyInit->funcReturn.Visit([&typeArgs](auto& funcReturn) -> RFuncReturn {
        using T = remove_cvref_t<decltype(funcReturn)>;

        if constexpr (same_as<T, RFuncReturn_None>)
            return RFuncReturn_None{};
        else if constexpr (same_as<T, RFuncReturn_Normal>)
            return RFuncReturn_Normal{funcReturn.type->Apply(typeArgs)};
        else if constexpr (same_as<T, RFuncReturn_NotSet>)
            return RFuncReturn_NotSet{};
        else static_assert(false);

    });
}

span<RFuncParameter> RCommonFuncDeclComponent::GetUnboundFuncParams()
{
    assert(o_lazyInit);
    return o_lazyInit->funcParameters;
}

RFuncParameter RCommonFuncDeclComponent::GetFuncParam(RTypeArguments* typeArgs, size_t index)
{
    assert(o_lazyInit);

    auto& unboundFuncParam = o_lazyInit->funcParameters[index];
    return unboundFuncParam.Apply(typeArgs);
}


vector<RType*> RCommonFuncDeclComponent::GetParamIds()
{
    assert(o_lazyInit);

    vector<RType*> result;
    for (auto& param : o_lazyInit->funcParameters)
        result.push_back(param.type);

    return result;
}

}