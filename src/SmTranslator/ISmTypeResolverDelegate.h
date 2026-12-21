#pragma once
#include "SmExpected.h"

namespace Citron {

class RDecl;

class ISmTypeResolverDelegate
{
public:
    // GetTypeMember를 할 수 있다
    virtual SmExpected<void> EnsureTypeMemberReady(RDecl* decl) = 0;
};

} // namespace Citron
