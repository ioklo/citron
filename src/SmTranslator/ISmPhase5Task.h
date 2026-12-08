#pragma once

#include "SmExpected.h"

namespace Citron {

struct SmPhase5Contexts;

// BuildNonTypeSymbolPhase가 끝난뒤 수행할 작업.
class ISmPhase5Task
{
public:
    virtual ~ISmPhase5Task() = default;
    virtual SmExpected<void> RunPhase5(SmPhase5Contexts& context) = 0;
};

} // namespace Citron
