// @public
#pragma once
#include "Infra/InfraConfig.h"

#include <cassert>

namespace Citron {

[[noreturn]] inline void unreachable() { assert(false); }

}