#include "Project.h"

#include <cstdint>
#include <format>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace pg {
namespace {
using namespace std;
// Fixed FNV-1a, independent of std::hash and host byte order.
string HashId(string key)
{
    uint64_t n = 14695981039346656037ull;
    for (unsigned char c : key) n = (n ^ c) * 1099511628211ull;
    return format("{:016x}", n);
}

string Quote(string value)
{
    ostringstream stream;
    stream << quoted(value);
    return stream.str();
}

string Scheme(string entries, string runnable = {}, bool passRoot = false)
{
    string xml = R"(<?xml version="1.0" encoding="UTF-8"?>
<Scheme version="1.7">
  <BuildAction parallelizeBuildables="YES" buildImplicitDependencies="YES">
    <BuildActionEntries>
)" + entries + "    </BuildActionEntries>\n  </BuildAction>\n";
    if (!runnable.empty())
    {
        xml += R"xml(  <LaunchAction buildConfiguration="Debug" useCustomWorkingDirectory="YES" customWorkingDirectory="$(SRCROOT)/..">
    <BuildableProductRunnable runnableDebuggingMode="0">
)xml" + runnable + "    </BuildableProductRunnable>\n";
        if (passRoot)
            xml += R"(    <CommandLineArguments>
      <CommandLineArgument argument="." isEnabled="YES"/>
    </CommandLineArguments>
)";
        xml += "  </LaunchAction>\n";
    }
    return xml + "</Scheme>\n";
}

struct Writer
{
    string solution;
    map<string, const Project*> index;
    map<string, string> keys;
    ostringstream objects;
    map<string, string> children, groupNames;
    string products, targets, entries;

    explicit Writer(string name) : solution(std::move(name)) {}

    string Id(string key)
    {
        auto name = solution + "/" + key;
        auto id = Upper(HashId("xcode/" + name) + HashId(name).substr(0, 8));
        auto [it, inserted] = keys.emplace(id, key);
        if (!inserted && it->second != key)
            throw runtime_error("Xcode ID collision: " + key + " and " + it->second);
        return id;
    }

    string Add(string type, string key, string fields)
    {
        auto id = Id(type + "/" + key);
        objects << "\t\t" << id << " = {isa = " << type << "; " << fields << " };\n";
        return id;
    }

    string Configurations(string name, string settings, string base = {})
    {
        string configs;
        for (string mode : {"Debug", "Release"})
            configs += Add("XCBuildConfiguration", name + "/" + mode,
                base + "name = " + mode + "; buildSettings = {" + settings + "};") + ",";
        return Add("XCConfigurationList", name,
            "buildConfigurations = (" + configs + "); defaultConfigurationName = Debug;");
    }

    void Groups(const set<string>& groups, string prefix, string parent)
    {
        for (auto& path : groups)
        {
            auto dir = fs::path(u8string(path.begin(), path.end()));
            auto outer = dir.has_parent_path() ? prefix + Utf8(dir.parent_path()) : parent;
            auto key = prefix + path;
            groupNames[key] = Utf8(dir.filename());
            children.try_emplace(key);
            children[outer] += Id("PBXGroup/" + key) + ",";
        }
    }

    string Sources(const Project& p)
    {
        string sources;
        auto prefix = "filter/" + p.id + "/";
        Groups(p.filters, prefix, p.name);
        for (auto& [file, filter] : p.files)
        {
            auto key = p.id + "/" + Utf8(file);
            auto type = p.sources.contains(file) ? "cpp" : "h";
            auto ref = Add("PBXFileReference", key, format(
                "lastKnownFileType = sourcecode.cpp.{}; path = {}; sourceTree = \"<group>\";", type, Quote(Utf8(file))));
            children[filter.empty() ? p.name : prefix + filter] += ref + ",";
            if (p.sources.contains(file))
                sources += Add("PBXBuildFile", "Sources/" + key, "fileRef = " + ref + ";") + ",";
        }
        return Add("PBXSourcesBuildPhase", p.name, "files = (" + sources + ");");
    }

    string Settings(const Project& p)
    {
        string paths, flags = "$(inherited)", linker = "$(inherited)";
        auto dir = "$(SRCROOT)/" + Utf8(p.root);
        paths = Quote("$(inherited)") + "," + Quote(dir) + "," + Quote(dir + "/Public/" + p.name) + ",";
        for (auto& dep : p.dependencies)
            paths += Quote("$(SRCROOT)/" + Utf8(index.at(dep)->root) + "/Public") + ",";
        for (auto& sheet : p.sheets)
        {
            if (sheet == "Common") continue;
            paths += Quote("$(" + sheet + "_HEADERS)") + ",";
            flags += " $(" + sheet + "_FLAGS)";
            linker += " $(" + sheet + "_LINK)";
        }
        if (p.kind != Kind::Runtime) linker += " $(VCPKG_ARCHIVES)";
        string settings = "HEADER_SEARCH_PATHS = (" + paths + "); OTHER_CPLUSPLUSFLAGS = " +
            Quote(flags) + "; OTHER_LDFLAGS = " + Quote(linker) + ";";
        if (p.kind != Kind::Program) settings += " EXECUTABLE_PREFIX = lib;";
        if (p.kind == Kind::Library)
            settings += " GCC_PREPROCESSOR_DEFINITIONS = (\"$(inherited)\", CITRON_" + Upper(p.name) + "_EXPORTS,);";
        return settings;
    }

    void Target(Outputs& out, const Project& p, bool llvm)
    {
        children[p.folder.empty() ? "" : "folder/" + p.folder] += Id("PBXGroup/" + p.name) + ",";
        children.try_emplace(p.name);
        bool program = p.kind == Kind::Program;
        bool dylib = p.kind == Kind::Library;
        auto product = program ? p.name : "lib" + p.name + (dylib ? ".dylib" : ".a");
        auto type = program ? "tool" : dylib ? "library.dynamic" : "library.static";
        auto fileType = program ? "compiled.mach-o.executable" : dylib ? "compiled.mach-o.dylib" : "archive.ar";
        auto ref = Add("PBXFileReference", "product/" + p.name, format(
            "explicitFileType = {}; path = {}; sourceTree = BUILT_PRODUCTS_DIR;", fileType, Quote(product)));
        products += ref + ",";

        string deps, libraries;
        for (auto& name : p.dependencies)
            deps += Add("PBXTargetDependency", p.name + "/" + name,
                "target = " + Id("PBXNativeTarget/" + name) + ";") + ",";
        if (program || dylib)
            for (auto& name : p.dependencies)
                libraries += Add("PBXBuildFile", "Frameworks/" + p.name + "/" + name,
                    "fileRef = " + Id("PBXFileReference/product/" + name) + ";") + ",";
        auto sources = Sources(p);
        auto frameworks = Add("PBXFrameworksBuildPhase", p.name, "files = (" + libraries + ");");
        auto configPath = solution + ".xcodeproj/Configs/" + p.name + ".xcconfig";
        string includes;
        for (auto& sheet : p.sheets)
            includes += "#include \"../../Props/" + sheet + ".xcconfig\"\n";
        includes += "#include \"VcpkgArchives.xcconfig\"\n";
        out.emplace(configPath, includes);
        auto base = Add("PBXFileReference", "settings/" + p.name,
            "lastKnownFileType = text.xcconfig; path = " + Quote(configPath) + "; sourceTree = SOURCE_ROOT;");
        children[p.name] += base + ",";
        auto configs = Configurations(p.name, Settings(p), "baseConfigurationReference = " + base + "; ");
        auto target = Add("PBXNativeTarget", p.name, format(
            "name = {0}; productName = {0}; productReference = {1}; productType = \"com.apple.product-type.{2}\"; "
            "buildConfigurationList = {3}; buildPhases = ({4},{5},); dependencies = ({6});",
            Quote(p.name), ref, type, configs, sources, frameworks, deps));
        targets += target + ",";

        auto buildable = format(R"(        <BuildableReference BuildableIdentifier="primary" BlueprintIdentifier="{}" BuildableName="{}" BlueprintName="{}" ReferencedContainer="container:{}.xcodeproj"/>
)", target, product, p.name, solution);
        auto entry = R"(      <BuildActionEntry buildForRunning="YES" buildForTesting="YES" buildForProfiling="YES" buildForArchiving="YES" buildForAnalyzing="YES">
)" + buildable + "      </BuildActionEntry>\n";
        out.emplace(solution + ".xcodeproj/xcshareddata/xcschemes/" + p.name + ".xcscheme",
            Scheme(entry, program ? buildable : "", solution == "CitronPP"));
        if (p.name != "Builder.Tests" && (llvm || p.name != "QlTranslator")) entries += entry;
    }

    void Finish(Outputs& out)
    {
        auto configs = Configurations("project", "");
        auto productGroup = Add("PBXGroup", "Products",
            "name = Products; sourceTree = \"<group>\"; children = (" + products + ");");
        children[""] += productGroup + ",";
        for (auto& [key, items] : children)
        {
            // Solution folders are virtual. Component roots anchor their subtrees on disk.
            string location;
            if (auto it = index.find(key); it != index.end())
                location = "name = " + Quote(key) + "; path = " +
                    Quote(Utf8(it->second->root)) + "; sourceTree = SOURCE_ROOT;";
            else if (key.empty())
                location = "sourceTree = \"<group>\";";
            else
                location = "name = " + Quote(groupNames.at(key)) + "; sourceTree = \"<group>\";";
            Add("PBXGroup", key, location + " children = (" + items + ");");
        }
        auto project = Add("PBXProject", solution, format(
            "buildConfigurationList = {}; compatibilityVersion = \"Xcode 14.0\"; mainGroup = {}; "
            "productRefGroup = {}; targets = ({});", configs, Id("PBXGroup/"), productGroup, targets));
        auto package = solution + ".xcodeproj/";
        out.emplace(package + "project.pbxproj",
            "// !$*UTF8*$!\n{\n\tarchiveVersion = 1;\n\tobjectVersion = 56;\n\tobjects = {\n" +
            objects.str() + "\t};\n\trootObject = " + project + ";\n}\n");
        out.emplace(package + "xcshareddata/xcschemes/" + solution + ".xcscheme", Scheme(entries));
    }
};
}

Outputs GenerateXcode(const Solution& solution, bool llvm)
{
    Outputs out;
    Writer writer{solution.name};
    writer.Groups(solution.folders, "folder/", "");
    for (auto& p : solution.projects) writer.index.emplace(p.name, &p);
    for (auto& p : solution.projects) writer.Target(out, p, llvm);
    writer.Finish(out);
    return out;
}
}
