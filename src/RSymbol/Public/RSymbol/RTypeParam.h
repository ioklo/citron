// @public
#pragma once
#include "RSymbol/RSymbolConfig.h"
#include <memory>
#include "Infra/Ref.h"
#include "Infra/RefPtr.h"
#include "RSymbol/RDecl.h"
#include "RSymbol/RTypeDecl.h"
#include "RSymbol/RNames.h"

namespace Citron {

using RFactoryPtr = std::shared_ptr<class RFactory>;

class RTypeParam
{
    // RTypeParamOwner를 만들지, 그냥 RDecl로 할지. 일단 쓰이는데가 있을때까지는 RDecl로 한다
    RDecl* owner;
    RName name;
    size_t globalIndex;
    RFactoryPtr rFactory;

public:
    RSYMBOL_API RTypeParam(RDecl* owner, RName&& name, size_t globalIndex, InRefPtr<RFactory> rFactory);
    RDecl* GetOwner() { return owner; }
    RName& GetName() { return name; }
    size_t GetGlobalIndex() { return globalIndex; }
};


} // namespace Citron
