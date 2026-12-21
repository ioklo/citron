// @public
#pragma once

#include <vector>
#include <string>
#include <span>

#include "QIR/QInsts.h"

namespace Citron {

// basic block
class QBlock
{
    std::string debugText;
    std::vector<QInst> insts;

    friend class QPrinter;

public:
    QBlock(std::string&& debugText)
        : debugText(std::move(debugText))
    {
    }
    
    std::string_view GetName() { return debugText; }
    std::span<QInst> GetInsts() { return insts; }
    QInst& GetInst(size_t index)
    {
        return insts[index];
    }

    void EmitInst(QInst&& inst)
    {
        insts.push_back(std::move(inst));
    }
};

}
