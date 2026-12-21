#include "Project.h"

#include <format>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace pg {
namespace {
using namespace std;
const fs::path root = "proj/xcode";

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
        xml += R"xml(  <LaunchAction buildConfiguration="Debug" useCustomWorkingDirectory="YES" customWorkingDirectory="$(SRCROOT)/../..">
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
    bool shared;
    Index index;
    map<string, string> keys;
    ostringstream objects;
    map<string, string> children;
    string products, targets, entries;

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

    string Sources(Project& p)
    {
        string sources;
        auto group = [&](const fs::path& dir) {
            return dir == p.root ? p.name : p.name + "/" + Utf8(dir.lexically_relative(p.root));
        };
        for (auto& dir : p.directories)
            if (dir != p.root)
                children[group(dir.parent_path())] += Id("PBXGroup/" + group(dir)) + ",";
        for (auto& file : p.files)
        {
            auto filename = Utf8(file.filename());
            auto key = p.name + "/" + filename;
            bool cpp = Upper(Utf8(file.extension())) == ".CPP";
            bool generated = file == Config(root, p.name);
            auto location = generated
                ? "name = " + Quote(filename) + "; path = " + Quote(Utf8(file.lexically_relative(root))) + "; sourceTree = SOURCE_ROOT;"
                : "path = " + Quote(filename) + "; sourceTree = \"<group>\";";
            auto ref = Add("PBXFileReference", key, format(
                "lastKnownFileType = sourcecode.cpp.{}; {}", cpp ? "cpp" : "h", location));
            auto parent = generated ? p.name : group(file.parent_path());
            children[parent] += ref + ",";
            if (cpp)
                sources += Add("PBXBuildFile", "Sources/" + key, "fileRef = " + ref + ";") + ",";
        }
        return Add("PBXSourcesBuildPhase", p.name, "files = (" + sources + ");");
    }

    string Settings(Project& p, const Links& links)
    {
        string paths, flags = "$(inherited)", linker = "$(inherited)";
        if (p.kind == Kind::Library) paths += Quote("$(SRCROOT)/generated/" + p.name) + ",";
        for (auto& dir : p.directories)
            paths += Quote("$(SRCROOT)/" + Utf8(dir.lexically_relative(root))) + ",";
        auto direct = p.dependencies;
        direct.push_back(p.name);
        for (auto& name : direct)
        {
            paths += Quote("$(SRCROOT)/include/_" + name) + ",";
            if (!index.at(name)->legacyConfig.empty())
                flags += " -include \"$(SRCROOT)/generated/" + name + "/LegacyConfig.h\"";
        }
        for (auto& package : p.packages)
        {
            paths += Quote("$(" + package + "_HEADERS)") + ",";
            flags += " $(" + package + "_FLAGS)";
        }
        // Xcode turns libFoo.a in Frameworks into -lFoo, which can pick up
        // a previous shared build in the same products directory.
        if (!shared && p.kind == Kind::Program)
            for (auto& name : links.projects)
                linker += " \"$(BUILT_PRODUCTS_DIR)/lib" + name + ".a\"";
        for (auto& package : links.packages)
            linker += " $(" + package + "_LINK)";
        string settings = "HEADER_SEARCH_PATHS = (" + paths + "); OTHER_CPLUSPLUSFLAGS = " +
            Quote(flags) + "; OTHER_LDFLAGS = " + Quote(linker) + ";";
        if (p.kind != Kind::Program) settings += " EXECUTABLE_PREFIX = lib;";
        if (shared && p.kind == Kind::Library)
            settings += " GCC_PREPROCESSOR_DEFINITIONS = (\"$(inherited)\", CITRON_" + Upper(p.name) + "_EXPORTS,);";
        return settings;
    }

    void Target(Outputs& out, Project& p, bool llvm)
    {
        if (!p.folder.empty() && !children.contains(p.folder))
            children[""] += Id("PBXGroup/" + p.folder) + ",";
        children[p.folder] += Id("PBXGroup/" + p.name) + ",";
        auto links = LinkInputs(index, p, shared);
        bool program = p.kind == Kind::Program;
        bool dylib = shared && p.kind == Kind::Library;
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
        if (shared && (program || dylib))
            for (auto& name : links.projects)
                libraries += Add("PBXBuildFile", "Frameworks/" + p.name + "/" + name,
                    "fileRef = " + Id("PBXFileReference/product/" + name) + ";") + ",";
        auto sources = Sources(p);
        auto frameworks = Add("PBXFrameworksBuildPhase", p.name, "files = (" + libraries + ");");
        auto configs = Configurations(p.name, Settings(p, links));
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
        auto common = Add("PBXFileReference", "Common.xcconfig",
            "lastKnownFileType = text.xcconfig; path = Common.xcconfig; sourceTree = SOURCE_ROOT;");
        auto configs = Configurations("project", "", "baseConfigurationReference = " + common + "; ");
        children[""] += common + ",";
        auto productGroup = Add("PBXGroup", "Products",
            "name = Products; sourceTree = \"<group>\"; children = (" + products + ");");
        children[""] += productGroup + ",";
        for (auto& [key, items] : children)
        {
            // Solution folders are virtual. Component roots anchor their subtrees on disk.
            string location;
            if (auto it = index.find(key); it != index.end())
                location = "name = " + Quote(key) + "; path = " +
                    Quote(Utf8(it->second->root.lexically_relative(root))) + "; sourceTree = SOURCE_ROOT;";
            else if (auto slash = key.rfind('/'); slash != string::npos)
                location = "path = " + Quote(key.substr(slash + 1)) + "; sourceTree = \"<group>\";";
            else
                location = "name = " + Quote(key) + "; sourceTree = \"<group>\";";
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

Outputs GenerateXcode(vector<Solution> solutions, bool shared, bool llvm)
{
    Outputs out;
    string workspace = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<Workspace version=\"1.0\">\n";
    for (auto& solution : solutions)
    {
        Writer writer{solution.name, shared};
        for (auto& p : solution.projects)
        {
            writer.index.emplace(p.name, &p);
            Headers(root, out, p, shared);
        }
        for (auto& p : solution.projects) writer.Target(out, p, llvm);
        writer.Finish(out);
        workspace += "  <FileRef location=\"group:" + solution.name + ".xcodeproj\"/>\n";
    }
    out.emplace("Citron.xcworkspace/contents.xcworkspacedata", workspace + "</Workspace>\n");
    return out;
}
}
