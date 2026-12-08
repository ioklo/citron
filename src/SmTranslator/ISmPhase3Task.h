#pragma once
#include "SmExpected.h"

namespace Citron {

struct SmPhase3Contexts;

class ISmPhase3Task
{
public:
    virtual ~ISmPhase3Task() = default;
    virtual SmExpected<void> RunPhase3(SmPhase3Contexts& contexts) = 0;
};

} // namespace Citron