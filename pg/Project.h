#pragma once

#include <filesystem>
#include <map>
#include <set>
#include <span>
#include <string>
#include <vector>

namespace pg {
namespace fs = std::filesystem;

enum class Kind { Library, Runtime, Program };

struct Project
{
    std::string folder;
    std::string name;
    Kind kind;
    std::vector<std::string> dependencies = {};
    std::vector<std::string> packages = {};

    fs::path root;
    std::set<fs::path> directories;
    std::set<fs::path> files;
    std::set<fs::path> publicHeaders;
};

struct Solution
{
    std::string name;
    std::string root;
    std::vector<Project> projects;
};

using Outputs = std::map<fs::path, std::string>;

inline std::string Utf8(const fs::path& path)
{
    auto bytes = path.generic_u8string();
    return {bytes.begin(), bytes.end()};
}

using Index = std::map<std::string, const Project*>;
inline const fs::path ForwardingRoot = "proj/forwarding-headers";

std::string Upper(std::string s);
std::string HashId(std::string key);
Outputs GenerateForwardingHeaders(std::span<const Solution> solutions);
Outputs GenerateVS(std::span<const Solution> solutions, bool llvm);
Outputs GenerateXcode(std::span<const Solution> solutions, bool llvm);
}
