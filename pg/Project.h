#pragma once

#include <filesystem>
#include <map>
#include <set>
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
    fs::path legacyConfig;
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

std::string Upper(std::string s);
using Index = std::map<std::string, Project*>;
struct Links
{
    std::set<std::string> projects;
    std::vector<std::string> packages;
};

std::string HashId(std::string key);
fs::path Config(const fs::path& root, std::string name);
void Headers(const fs::path& root, Outputs& out, Project& p, bool shared);
Links LinkInputs(const Index& index, Project& p, bool shared);
Outputs GenerateVS(std::vector<Solution> solutions, bool shared, bool llvm);
Outputs GenerateXcode(std::vector<Solution> solutions, bool shared, bool llvm);
}
