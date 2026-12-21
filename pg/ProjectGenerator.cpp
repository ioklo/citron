#include "Project.h"

#include <algorithm>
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
    auto legacy = p.root / "Public" / p.name;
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

        if (p.kind == Kind::Library && path.filename() == p.name + "Config.h")
        {
            if (path.parent_path() != legacy) throw runtime_error("Generated Config conflict: " + path.string());
            p.legacyConfig = path;
            continue;
        }
        p.files.insert(path);
        for (auto dir = path.parent_path(); dir != p.root; dir = dir.parent_path())
            p.directories.insert(dir);
        // Temporary compatibility for the pre-@public layout.
        if (ext != ".CPP" && (path.parent_path() == legacy || IsPublic(path)))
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
            bool header = (line.starts_with("include/") || line.starts_with("generated/")) &&
                (ext == ".H" || ext == ".HPP");
            if (!project && !header)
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
    bool shared = true, llvm = false;
    for (int i = 1; i < argc; ++i)
    {
        std::string_view arg(argv[i]);
        if (arg == "--static") shared = false;
        else if (arg == "--llvm") llvm = true;
        else throw std::runtime_error("Usage: ProjectGenerator [--static] [--llvm]");
    }
    if (!fs::exists("src") && fs::exists("../pg/ProjectGenerator.vcxproj")) fs::current_path("..");
    auto solutions = Projects();
    for (auto& solution : solutions) Scan(solution);
    auto outputs = GenerateVS(solutions, shared, llvm);
    Save("proj/vs", outputs);
}
catch (const std::exception& e)
{
    std::cerr << "ProjectGenerator: " << e.what() << '\n';
    return 1;
}
