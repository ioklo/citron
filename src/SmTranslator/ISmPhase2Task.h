#pragma once

#include "SmExpected.h"

namespace Citron {

class SmPhase2Context;

// base struct / interface 관계를 resolve 하고 상속 트리를 확정하는 단계
class ISmPhase2Task
{
public:
    virtual ~ISmPhase2Task() = default;
    virtual SmExpected<void> RunPhase2(SmPhase2Context& context) = 0;
};

} // namespace Citron