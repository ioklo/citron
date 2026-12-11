#pragma once

#include "SmExpected.h"

namespace Citron {

class SmPhase4Context;

// 위의 TypeHierarchy가 있어야 TypeExp를 제대로 resolve할 수 있다
// TypeExp를 resolve하고, 타입을 제외한 나머지 symbol을 추가하는 단계
class ISmPhase4Task
{
public:
    virtual ~ISmPhase4Task() = default;

    virtual RDecl* ISmPhase4Task_GetDecl() = 0;
    virtual SmExpected<void> RunPhase4(SmPhase4Context& context) = 0;
};

} // namespace Citron