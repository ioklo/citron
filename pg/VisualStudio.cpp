#include "Project.h"

#include <sstream>
#include <stdexcept>

namespace pg {
using namespace std;

string Guid(string name)
{
    auto id = HashId("vs/project/" + name) + HashId("citron/project/" + name);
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

constexpr auto xml = "<Project xmlns=\"http://schemas.microsoft.com/developer/msbuild/2003\">\n";

void WriteProject(Outputs& out, Project& p, const Index& index, bool shared)
{
    auto [refs, packages] = LinkInputs(index, p, shared);
    set<string> direct(p.dependencies.begin(), p.dependencies.end());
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
            auto folder = file == Config(vs, p.name) ? "Generated" : XmlPath(file.parent_path().lexically_relative(p.root));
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

Outputs GenerateVS(vector<Solution> solutions, bool shared, bool llvm)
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
            Headers(vs, out, p, shared);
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
