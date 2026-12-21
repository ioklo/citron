#pragma once
#include "SmTypeResolveScope.h"

namespace Citron {

class RFactory;
class ISmTypeResolverDelegate;

struct SmTypeTranslationContexts
{
    SmTypeResolveScope scope;
    RFactory* rFactory;
    ISmTypeResolverDelegate* delegate;
};


} // namespace Citron
