#pragma once
#include "SmTypeResolveScope.h"

namespace Citron {

class RFactory;
class ISmTypeTranslationEventHandler;

struct SmTypeTranslationContexts
{
    SmTypeResolveScope scope;
    RFactory* rFactory;
    ISmTypeTranslationEventHandler* eventHandler;
};


} // namespace Citron
