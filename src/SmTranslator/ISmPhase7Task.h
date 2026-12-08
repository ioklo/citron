#pragma once

#include "SmExpected.h"

namespace Citron {

struct MFuncBody;
class SmPhase7Context;

class ISmPhase7Task
{
public:
    virtual ~ISmPhase7Task() = default;
    virtual SmExpected<MFuncBody> RunPhase7(SmPhase7Context& context) = 0;
};

} // namespace Citron

