#include "Project.h"

#include <algorithm>
#include <cstdint>
#include <format>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace pg {
using namespace std;

vector<Solution> Projects()
{
    using enum Kind;
    return {
        {"Citron", "src", {
            {"00_Core", "Infra", Library},
            {"00_Core", "Logging", Library},
            {"01_Syntax", "Syntax", Library, {"Infra"}},
            {"02_Symbol", "ESymbol", Library, {"Infra"}},
            {"02_Symbol", "NSymbol", Library, {"ESymbol", "Infra", "RSymbol"}},
            {"02_Symbol", "RSymbol", Library, {"ESymbol", "Infra"}},
            {"03_MIR", "MIR", Library, {"ESymbol", "Infra", "NSymbol", "RSymbol"}},
            {"04_QIR", "QEvaluator.Tests", Program, {"Infra", "NSymbol", "QEvaluator", "QIR", "RSymbol"}, {"GoogleTest"}},
            {"04_QIR", "QEvaluator", Library, {"Infra", "Logging", "NSymbol", "QIR", "RSymbol"}},
            {"04_QIR", "QIR", Library, {"Infra", "NSymbol", "RSymbol"}},
            {"05_TextAnalysis", "TextAnalysis.Tests", Program, {"Infra", "Syntax", "TextAnalysis"}, {"GoogleTest"}},
            {"05_TextAnalysis", "TextAnalysis", Library, {"Infra", "Syntax"}, {"ICU", "UtfCpp"}},
            {"06_SmTranslator", "SmTranslator", Library, {"ESymbol", "Infra", "Logging", "MIR", "NSymbol", "RSymbol", "Syntax"}},
            {"07_MqTranslator", "MqTranslator", Library, {"Infra", "Logging", "MIR", "NSymbol", "QIR", "RSymbol"}},
            {"08_QlTranslator", "QlTranslator", Library, {"Infra", "NSymbol", "QIR", "RSymbol"}, {"LLVM"}},
            {"09_RuntimeLibrary", "RuntimeLibrary", Runtime},
            {"10_Builder", "Builder.Tests", Program, {"Builder"}, {"GoogleTest"}},
            {"10_Builder", "Builder", Library},
            {"11_Tools", "SyntaxPrinter", Program, {"Infra", "Syntax", "TextAnalysis"}, {}, "Tools/SyntaxPrinter"},
            {"12_EvalTests", "EvalTests", Program, {"ESymbol", "Infra", "MqTranslator", "Logging", "MIR", "NSymbol",
                "QEvaluator", "QIR", "RSymbol", "SmTranslator", "Syntax", "TextAnalysis"}, {"GoogleTest"}},
            {"", "TestConsole", Program, {"Syntax"}},
        }},
        {"CitronPP", "pp", {
            {"", "CodeGenerator", Program},
            {"", "DocUpdater", Program, {}, {"BoostAlgorithm"}},
            {"", "TestGenerator", Program, {}, {"BoostAlgorithm"}},
        }}
    };
}

string Upper(string s)
{
    for (char& c : s)
        if ('a' <= c && c <= 'z') c -= 'a' - 'A';
    return s;
}

// Fixed FNV-1a, independent of std::hash and host byte order.
string HashId(string key)
{
    uint64_t n = 14695981039346656037ull;
    for (unsigned char c : key) n = (n ^ c) * 1099511628211ull;
    return format("{:016x}", n);
}

void CheckDependencies(const Index& index, const Project& p, set<string>& names, set<string>& visiting)
{
    if (!visiting.insert(p.name).second) throw runtime_error("Dependency cycle: " + p.name);
    for (auto& dep : p.dependencies)
    {
        if (names.contains(dep)) continue;
        if (!index.contains(dep)) throw runtime_error("Unknown dependency: " + dep);
        CheckDependencies(index, *index.at(dep), names, visiting);
        names.insert(dep);
    }
    visiting.erase(p.name);
}

bool IsPublic(const fs::path& file)
{
    ifstream input(file, ios::binary);
    if (!input) throw runtime_error("Cannot open " + file.string());
    string line;
    getline(input, line);
    if (line.starts_with("\xEF\xBB\xBF")) line.erase(0, 3);
    if (line.ends_with('\r')) line.pop_back();
    return line == "// @public";
}

bool IsBuildDirectory(string name)
{
    static const set<string> ignored = {".vs", ".idea", ".vscode", "x64", "ARM64", "Debug", "Release",
        "out", "packages", "TestResults", "vcpkg_installed", "obj", "bin"};
    return ignored.contains(name) || name.starts_with("cmake-build-");
}

void Collect(Project& p)
{
    map<string, fs::path> names;
    p.directories.insert(p.root);
    for (fs::recursive_directory_iterator it(p.root), end; it != end; ++it)
    {
        auto path = it->path();
        if (it->is_directory())
        {
            if (IsBuildDirectory(Utf8(path.filename()))) it.disable_recursion_pending();
            continue;
        }
        auto ext = Upper(Utf8(path.extension()));
        if (ext != ".H" && ext != ".CPP" && ext != ".HPP") continue;

        auto [prev, inserted] = names.emplace(Upper(Utf8(path.filename())), path);
        if (!inserted) throw runtime_error("Duplicate filename: " + prev->second.string() + " and " + path.string());

        p.files.insert(path);
        for (auto dir = path.parent_path(); dir != p.root; dir = dir.parent_path())
            p.directories.insert(dir);
        // Temporary compatibility for the pre-@public layout.
        if (ext != ".CPP" && IsPublic(path))
            p.publicHeaders.insert(path);
    }
}

void Scan(Solution& solution)
{
    set<fs::path> roots, parents;
    for (auto& p : solution.projects)
    {
        if (p.root.empty()) p.root = p.name;
        p.root = fs::path(solution.root) / p.root;
        roots.insert(p.root);
        for (auto dir = p.root.parent_path(); !dir.empty(); dir = dir.parent_path())
            parents.insert(dir);
        Collect(p);
    }
    Index index;
    for (auto& p : solution.projects) index.emplace(p.name, &p);
    set<string> checked, visiting;
    for (auto& p : solution.projects)
        CheckDependencies(index, p, checked, visiting);

    for (auto& dir : parents)
        for (auto& item : fs::directory_iterator(dir))
        {
            auto path = item.path();
            if (!item.is_directory() || roots.contains(path) || parents.contains(path)) continue;
            if (IsBuildDirectory(Utf8(path.filename())) || path == "pp/CMakeSourcesGenerator") continue;
            throw runtime_error("Unregistered directory: " + path.string());
        }
}

string Read(const fs::path& path)
{
    ifstream in(path, ios::binary);
    if (!in) throw runtime_error("Cannot read " + path.string());
    return {istreambuf_iterator<char>(in), {}};
}

void Save(const fs::path& root, Outputs& outputs)
{
    // Only remove previously recorded generated files. Keep all IDE/user settings.
    auto manifest = root / "ProjectGenerator.files";
    ostringstream list;
    for (auto& [file, body] : outputs) list << Utf8(file) << '\n';

    if (fs::exists(manifest))
    {
        istringstream old(Read(manifest));
        for (string line; getline(old, line); )
        {
            if (line.ends_with('\r')) line.pop_back();
            fs::path path(u8string(line.begin(), line.end()));
            if (outputs.contains(path)) continue;
            if (path.has_root_path() || path.lexically_normal() != path || line.starts_with(".."))
                throw runtime_error("Invalid manifest path: " + line);
            auto ext = Upper(Utf8(path.extension()));
            bool project = !path.has_parent_path() &&
                (ext == ".VCXPROJ" || ext == ".SLNX" || line.ends_with(".vcxproj.filters"));
            // Old IDE manifests also own the former per-IDE headers.
            bool headerPath = root == ForwardingRoot
                ? line.starts_with("_")
                : line.starts_with("include/") || line.starts_with("generated/");
            bool header = headerPath &&
                (ext == ".H" || ext == ".HPP");
            auto parent = path.parent_path();
            bool xcode = (parent.extension() == ".xcworkspace" && path.filename() == "contents.xcworkspacedata") ||
                (parent.extension() == ".xcodeproj" && path.filename() == "project.pbxproj") ||
                (parent.filename() == "xcschemes" && parent.parent_path().filename() == "xcshareddata" &&
                    parent.parent_path().parent_path().extension() == ".xcodeproj" && ext == ".XCSCHEME");
            if (!project && !header && !xcode)
                throw runtime_error("Unexpected manifest entry: " + line);
            if (fs::is_regular_file(root / path)) fs::remove(root / path);
        }
    }
    outputs.emplace("ProjectGenerator.files", list.str());
    int changed = 0;
    for (auto& [file, body] : outputs)
    {
        auto path = root / file;
        if (fs::exists(path) && Read(path) == body) continue;
        fs::create_directories(path.parent_path());
        ofstream out(path, ios::binary);
        out.exceptions(ios::failbit | ios::badbit);
        out << body;
        out.close();
        ++changed;
    }
    cout << outputs.size() << " files, " << changed << " written\n";
}
}

int main(int argc, char** argv)
try
{
    using namespace pg;
    bool llvm = false;
    for (int i = 1; i < argc; ++i)
    {
        std::string_view arg(argv[i]);
        if (arg == "--llvm") llvm = true;
        else throw std::runtime_error("Usage: ProjectGenerator [--llvm]");
    }
    if (!fs::exists("src") && fs::exists("../pg/ProjectGenerator.vcxproj")) fs::current_path("..");
    auto solutions = Projects();
    for (auto& solution : solutions) Scan(solution);
    auto headers = GenerateForwardingHeaders(solutions);
    auto outputs = GenerateVS(solutions, llvm);
    auto xcode = GenerateXcode(solutions, llvm);
    Save(ForwardingRoot, headers);
    Save("proj/vs", outputs);
    Save("proj/xcode", xcode);
}
catch (const std::exception& e)
{
    std::cerr << "ProjectGenerator: " << e.what() << '\n';
    return 1;
}
