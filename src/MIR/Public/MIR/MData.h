// @public
#pragma once
#include "MIR/MIRConfig.h"

#include <vector>
#include <span>
#include "MIR/MFuncBody.h"

namespace Citron {

class MData
{   
    std::vector<MFuncBody> funcBodies;
public:

    MIR_API MData(std::vector<MFuncBody>&& funcBodies);
    std::span<MFuncBody> GetAllFuncBodies() { return funcBodies; }
};

} // namespace Citron