#include "Project.h"

#include <stdexcept>

namespace pg {

Outputs GenerateForwardingHeaders(std::span<const Solution> solutions)
{
    Outputs out;
    for (auto& solution : solutions)
    {
        for (auto& project : solution.projects)
        {
            auto dir = fs::path("_" + project.name) / project.name;
            for (auto& header : project.publicHeaders)
            {
                auto file = dir / header.filename();
                auto relative = header.lexically_relative(ForwardingRoot / dir);
                if (!out.emplace(file, "#include \"" + Utf8(relative) + "\"\n").second)
                    throw std::runtime_error("Duplicate forwarding header: " + Utf8(file));
            }
        }
    }
    return out;
}

}
