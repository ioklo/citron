#include "Project.h"

#include <algorithm>
#include <cstdint>
#include <format>
#include <sstream>
#include <stdexcept>

namespace pg {
using namespace std;

string Guid(string name)
{
    // Two fixed FNV-1a streams, independent of std::hash and host byte order.
    auto hash = [](string key) {
        uint64_t n = 14695981039346656037ull;
        for (unsigned char c : key) n = (n ^ c) * 1099511628211ull;
        return format("{:016x}", n);
    };
    auto id = hash("vs/project/" + name) + hash("citron/project/" + name);
    return id.substr(0, 8) + "-" + id.substr(8, 4) + "-" + id.substr(12, 4) + "-" +
        id.substr(16, 4) + "-" + id.substr(20);
}

string XmlPath(const fs::path& path)
{
    string s;
    for (char c : Utf8(path))
    {
        if (c == '/') s += '\\';
        else if (c == '&') s += "&amp;";
        else if (c == '"') s += "&quot;";
        else if (c == '<') s += "&lt;";
        else if (c == '>') s += "&gt;";
        else s += c;
    }
    return s;
}

const fs::path vs = "proj/vs";

fs::path Config(string name)
{
    return vs / "generated" / name / (name + "Config.h");
}

void Headers(Outputs& out, Project& p, bool shared)
{
    if (p.kind == Kind::Library)
    {
        auto api = Upper(p.name) + "_API";
        auto exports = "CITRON_" + Upper(p.name) + "_EXPORTS";
        string body = "// @public\n#pragma once\n\n";
        if (!shared) body += "#define " + api + "\n";
        else body += format(
            "#if defined(_WIN32)\n"
            "#  if defined({0})\n#    define {1} __declspec(dllexport)\n"
            "#  else\n#    define {1} __declspec(dllimport)\n#  endif\n"
            "#elif defined({0})\n#  define {1} __attribute__((visibility(\"default\")))\n"
            "#else\n#  define {1}\n#endif\n", exports, api);
        auto config = Config(p.name);
        out.emplace(config.lexically_relative(vs), body);
        p.publicHeaders.insert(config);
        p.files.insert(config);

        // Existing quoted includes still find a sibling Config.h first. Consume
        // its #pragma once before applying the generated definition via /FI.
        if (!p.legacyConfig.empty())
        {
            auto shim = config.parent_path() / "LegacyConfig.h";
            out.emplace(shim.lexically_relative(vs), format(
                "#pragma once\n#include \"{}\"\n#undef {}\n#include \"{}\"\n",
                p.legacyConfig.lexically_relative(shim.parent_path()).generic_string(), api, config.filename().string()));
        }
    }
    for (auto& header : p.publicHeaders)
    {
        auto dir = vs / "include" / ("_" + p.name) / p.name;
        out.emplace((dir / header.filename()).lexically_relative(vs),
            "#include \"" + Utf8(header.lexically_relative(dir)) + "\"\n");
    }
}

using Index = map<string, Project*>;

void Dependencies(const Index& index, Project& p, set<string>& names, set<string>& visiting)
{
    if (!visiting.insert(p.name).second) throw runtime_error("Dependency cycle: " + p.name);
    for (auto& dep : p.dependencies)
    {
        if (names.contains(dep)) continue;
        if (!index.contains(dep)) throw runtime_error("Unknown dependency: " + dep);
        Dependencies(index, *index.at(dep), names, visiting);
        names.insert(dep);
    }
    visiting.erase(p.name);
}

constexpr auto xml = "<Project xmlns=\"http://schemas.microsoft.com/developer/msbuild/2003\">\n";

void WriteProject(Outputs& out, Project& p, const Index& index, bool shared)
{
    set<string> deps, visiting;
    Dependencies(index, p, deps, visiting);
    set<string> direct(p.dependencies.begin(), p.dependencies.end());
    auto refs = !shared && p.kind == Kind::Program ? deps : direct;
    auto packages = p.packages;
    if (!shared && p.kind == Kind::Program)
        for (auto& ref : refs)
            for (auto& package : index.at(ref)->packages)
                if (ranges::find(packages, package) == packages.end()) packages.push_back(package);

    auto type = p.kind == Kind::Program ? "Application" :
        shared && p.kind == Kind::Library ? "DynamicLibrary" : "StaticLibrary";
    ostringstream project, filters;
    project << xml << R"(  <ItemGroup Label="ProjectConfigurations">
    <ProjectConfiguration Include="Debug|x64"><Configuration>Debug</Configuration><Platform>x64</Platform></ProjectConfiguration>
    <ProjectConfiguration Include="Debug|ARM64"><Configuration>Debug</Configuration><Platform>ARM64</Platform></ProjectConfiguration>
    <ProjectConfiguration Include="Release|x64"><Configuration>Release</Configuration><Platform>x64</Platform></ProjectConfiguration>
    <ProjectConfiguration Include="Release|ARM64"><Configuration>Release</Configuration><Platform>ARM64</Platform></ProjectConfiguration>
  </ItemGroup>
  <PropertyGroup Label="Globals">
    <ProjectGuid>{)" << Guid(p.name) << R"(}</ProjectGuid>
    <WindowsTargetPlatformVersion>10.0</WindowsTargetPlatformVersion>
    <VcpkgEnabled>false</VcpkgEnabled>
    <VcpkgManifestInstall>false</VcpkgManifestInstall>
  </PropertyGroup>
  <Import Project="$(VCTargetsPath)\Microsoft.Cpp.Default.props" />
  <PropertyGroup Label="Configuration">
    <ConfigurationType>)" << type << R"(</ConfigurationType>
    <PlatformToolset>v145</PlatformToolset>
    <UseDebugLibraries Condition="'$(Configuration)'=='Debug'">true</UseDebugLibraries>
    <UseDebugLibraries Condition="'$(Configuration)'=='Release'">false</UseDebugLibraries>
    <CharacterSet>Unicode</CharacterSet>
  </PropertyGroup>
  <Import Project="$(VCTargetsPath)\Microsoft.Cpp.props" />
  <ImportGroup Label="PropertySheets">
    <Import Project="Common.props" />
)";
    for (auto& package : packages) project << "    <Import Project=\"" << package << ".props\" />\n";
    project << "  </ImportGroup>\n  <ItemDefinitionGroup>\n    <ClCompile>\n";
    if (shared && p.kind == Kind::Library)
        project << "      <PreprocessorDefinitions>CITRON_" << Upper(p.name)
            << "_EXPORTS;%(PreprocessorDefinitions)</PreprocessorDefinitions>\n";

    direct.insert(p.name);
    project << "      <AdditionalIncludeDirectories>";
    if (p.kind == Kind::Library) project << "$(ProjectDir)generated\\" << p.name << ";";
    for (auto& dir : p.directories) project << "$(ProjectDir)" << XmlPath(dir.lexically_relative(vs)) << ";";
    for (auto& dep : direct) project << "$(ProjectDir)include\\_" << dep << ";";
    project << "%(AdditionalIncludeDirectories)</AdditionalIncludeDirectories>\n";
    string forced;
    for (auto& dep : direct)
        if (!index.at(dep)->legacyConfig.empty()) forced += "$(ProjectDir)generated\\" + dep + "\\LegacyConfig.h;";
    if (!forced.empty())
        project << "      <ForcedIncludeFiles>" << forced << "%(ForcedIncludeFiles)</ForcedIncludeFiles>\n";
    project << "    </ClCompile>\n  </ItemDefinitionGroup>\n";
    filters << xml << "  <ItemGroup>\n";
    for (auto& dir : p.directories)
        if (dir != p.root) filters << "    <Filter Include=\"" << XmlPath(dir.lexically_relative(p.root)) << "\" />\n";
    if (p.kind == Kind::Library) filters << "    <Filter Include=\"Generated\" />\n";
    filters << "  </ItemGroup>\n  <ItemGroup>\n";
    project << "  <ItemGroup>\n";
    for (auto& file : p.files)
    {
        string tag = Upper(file.extension().string()) == ".CPP" ? "ClCompile" : "ClInclude";
        auto item = "    <" + tag + " Include=\"" + XmlPath(file.lexically_relative(vs)) + "\"";
        project << item << " />\n";
        if (file.parent_path() == p.root) filters << item << " />\n";
        else
        {
            auto folder = file == Config(p.name) ? "Generated" : XmlPath(file.parent_path().lexically_relative(p.root));
            filters << item << "><Filter>" << folder << "</Filter></" << tag << ">\n";
        }
    }
    filters << "  </ItemGroup>\n</Project>\n";
    project << "  </ItemGroup>\n";
    if (!refs.empty())
    {
        project << "  <ItemGroup>\n";
        for (auto& ref : refs)
            project << "    <ProjectReference Include=\"" << ref << ".vcxproj\">\n      <Project>{"
                << Guid(ref) << "}</Project>\n    </ProjectReference>\n";
        project << "  </ItemGroup>\n";
    }
    project << "  <Import Project=\"$(VCTargetsPath)\\Microsoft.Cpp.targets\" />\n</Project>\n";
    out.emplace(p.name + ".vcxproj", project.str());
    out.emplace(p.name + ".vcxproj.filters", filters.str());
}

Outputs GenerateVS(vector<Solution>& solutions, bool shared, bool llvm)
{
    Outputs out;
    set<string> ids;
    for (auto& solution : solutions)
    {
        Index index;
        for (auto& p : solution.projects)
        {
            if (!ids.insert(Guid(p.name)).second) throw runtime_error("Duplicate GUID: " + p.name);
            index.emplace(p.name, &p);
            Headers(out, p, shared);
        }
        ostringstream sln;
        sln << "<Solution>\n  <Configurations>\n    <Platform Name=\"ARM64\" />\n"
            "    <Platform Name=\"x64\" />\n  </Configurations>\n";
        string folder;
        for (auto& p : solution.projects)
        {
            WriteProject(out, p, index, shared);
            if (folder != p.folder)
            {
                if (!folder.empty()) sln << "  </Folder>\n";
                folder = p.folder;
                if (!folder.empty()) sln << "  <Folder Name=\"/" << folder << "/\">\n";
            }
            string indent = folder.empty() ? "  " : "    ";
            sln << indent << "<Project Path=\"" << p.name << ".vcxproj\" Id=\"" << Guid(p.name) << "\"";
            if (p.name == "Builder.Tests" || (p.name == "QlTranslator" && !llvm))
                sln << ">\n" << indent << "  <Build Project=\"false\" />\n" << indent << "</Project>\n";
            else sln << " />\n";
        }
        if (!folder.empty()) sln << "  </Folder>\n";
        sln << "</Solution>\n";
        out.emplace(solution.name + ".slnx", sln.str());
    }
    return out;
}
}
