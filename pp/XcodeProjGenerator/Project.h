#pragma once

#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace pg {
namespace fs = std::filesystem;
using Outputs = std::map<fs::path, std::string>;

enum class Kind { Program, Library, Runtime };

struct Project
{
    std::string name, id, folder;
    Kind kind;
    fs::path root;
    std::vector<std::string> dependencies, sheets;
    std::set<std::string> filters;
    std::map<fs::path, std::string> files;
    std::set<fs::path> sources;
};

struct Solution
{
    std::string name;
    std::set<std::string> folders;
    std::vector<Project> projects;
};

inline std::string Utf8(const fs::path& path)
{
    auto bytes = path.generic_u8string();
    return {bytes.begin(), bytes.end()};
}

std::string Upper(std::string s);
Solution ReadSolution(const fs::path& file);
Outputs GenerateXcode(const Solution& solution, bool llvm);
}
