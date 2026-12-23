#include "Project.h"

#include <fstream>
#include <iostream>
#include <stdexcept>

namespace pg {
using namespace std;

void Write(const fs::path& path, const string& body)
{
    if (fs::exists(path))
    {
        ifstream input(path, ios::binary);
        if (!input) throw runtime_error("Cannot read " + Utf8(path));
        if (string(istreambuf_iterator<char>(input), {}) == body) return;
    }
    fs::create_directories(path.parent_path());
    ofstream output(path, ios::binary);
    output.exceptions(ios::failbit | ios::badbit);
    output << body;
    output.close();
}

// Only the immediate lib directory participates in auto-linking.
// Libraries in manual-link (notably test runners) require explicit opt-in.
string ArchiveSettings(const fs::path& installed)
{
    string settings;
    for (string arch : {"arm64", "x86_64"})
    {
        auto triplet = arch == "arm64" ? "arm64-osx" : "x64-osx";
        for (string config : {"Debug", "Release"})
        {
            auto dir = installed / triplet / (config == "Debug" ? "debug/lib" : "lib");
            set<string> archives;
            if (fs::is_directory(dir))
            {
                for (auto& entry : fs::directory_iterator(dir))
                {
                    if (entry.path().extension() != ".a" || !entry.is_regular_file()) continue;
                    auto name = Utf8(entry.path().filename());
                    if (name == "libgtest_main.a" || name == "libgmock_main.a") continue;
                    if (name.find_first_of("\"$\\\r\n") != string::npos)
                        throw runtime_error("Unsupported archive name: " + name);
                    archives.insert(name);
                }
            }
            settings += "VCPKG_ARCHIVES[arch=" + arch + "][config=" + config + "] =";
            for (auto& name : archives)
                settings += " \"$(VCPKG_LIB)/" + name + "\"";
            settings += "\n";
        }
    }
    return settings;
}

void Save(const fs::path& root, const Solution& solution, bool llvm, const string& archives)
{
    auto outputs = GenerateXcode(solution, llvm);
    auto package = fs::path(solution.name + ".xcodeproj");
    outputs.emplace(package / "Configs/VcpkgArchives.xcconfig", archives);
    auto manifest = root / package / "XcodeProjGenerator.files";
    string list;
    for (auto& [file, body] : outputs)
    {
        Write(root / file, body);
        list += Utf8(file) + "\n";
    }

    // Only prune previously generated schemes and configs. Preserve user data.
    ifstream previous(manifest);
    for (string line; getline(previous, line); )
    {
        auto file = fs::path(u8string(line.begin(), line.end()));
        if (outputs.contains(file)) continue;
        if ((file.parent_path() == package / "Configs" && file.extension() == ".xcconfig") ||
            (file.parent_path() == package / "xcshareddata/xcschemes" && file.extension() == ".xcscheme"))
            fs::remove(root / file);
    }
    previous.close();
    Write(manifest, list);
    cout << Utf8(root / package) << " (" << solution.projects.size() << " targets)\n";
}
}

int main(int argc, char** argv)
try
{
    using namespace pg;
    bool llvm = false;
    for (int i = 1; i < argc; ++i)
    {
        if (std::string_view(argv[i]) == "--llvm") llvm = true;
        else throw std::runtime_error("Usage: XcodeProjGenerator [--llvm]");
    }
    auto root = fs::current_path();
    if (!fs::exists(root / "src/Citron.slnx"))
        root = fs::absolute(argv[0]).parent_path();
    while (!fs::is_regular_file(root / "src/Citron.slnx") || !fs::is_regular_file(root / "pp/CitronPP.slnx"))
    {
        if (root == root.parent_path()) throw std::runtime_error("Run inside the Citron repository");
        root = root.parent_path();
    }
    auto citron = ReadSolution(root / "src/Citron.slnx");
    auto tools = ReadSolution(root / "pp/CitronPP.slnx");
    auto archives = ArchiveSettings(root / "vcpkg_installed");
    Save(root / "src", citron, llvm, archives);
    Save(root / "pp", tools, llvm, archives);
}
catch (const std::exception& error)
{
    std::cerr << "XcodeProjGenerator: " << error.what() << '\n';
    return 1;
}
