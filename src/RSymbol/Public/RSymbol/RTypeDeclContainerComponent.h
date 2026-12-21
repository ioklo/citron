// @public
#pragma once

#include "RSymbol/RSymbolConfig.h"

#include <vector>
#include <unordered_map>
#include <optional>
#include "Infra/Ref.h"
#include "RSymbol/RIdentifier.h"
#include "RSymbol/RTypeDecl.h"
#include "RSymbol/RNames.h"

namespace Citron {

class RTypeDeclContainerComponent
{
public:
    std::vector<RTypeDecl*> types;
    std::unordered_map<RName, RTypeDecl*> typeDict;

public:
    RSYMBOL_API RTypeDeclContainerComponent();

    RSYMBOL_API size_t GetTypeCount();
    RSYMBOL_API RTypeDecl* GetType(int index);
    RSYMBOL_API void AddType(RTypeDecl* typeDecl);

    RSYMBOL_API RTypeDecl* GetTypeMember(InRef<RName> name);
};

}