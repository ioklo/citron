#include "Project.h"

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <utility>
#include <pugixml.hpp>

namespace pg {
using namespace std;

string Upper(string s)
{
    for (char& c : s)
        if ('a' <= c && c <= 'z') c -= 'a' - 'A';
    return s;
}

namespace {
using Node = pugi::xml_node;

fs::path RelativePath(string value)
{
    ranges::replace(value, '\\', '/');
    auto path = fs::path(u8string(value.begin(), value.end()));
    if (value.empty() || value.find_first_of(":$%*?;") != string::npos || path.has_root_path())
        throw runtime_error("Expected a literal relative path: " + value);
    return path.lexically_normal();
}

struct Xml
{
    fs::path file;
    pugi::xml_document document;
    Node root;

    explicit Xml(fs::path path, const char* tag = "Project") : file(std::move(path))
    {
        auto result = document.load_file(file.c_str());
        if (!result) throw runtime_error(Utf8(file) + " at " + to_string(result.offset) + ": " + result.description());
        root = document.child(tag);
        if (!root) throw runtime_error(Utf8(file) + ": missing " + tag);
    }

    [[noreturn]] void Error(Node node, string message) const
    {
        throw runtime_error(Utf8(file) + " at " + to_string(node.offset_debug()) + ": " + message);
    }

    string Required(Node node, const char* name) const
    {
        string value = node.attribute(name).value();
        if (value.empty()) Error(node, string("Missing ") + name);
        return value;
    }

    void CheckItem(Node node) const
    {
        if (node.attribute("Condition") || node.parent().attribute("Condition") || node.child("ExcludedFromBuild"))
            Error(node, string("Unsupported conditional item: ") + node.attribute("Include").value());
    }
};

void AddGroup(set<string>& groups, string path)
{
    while (!path.empty())
    {
        groups.insert(path);
        auto slash = path.rfind('/');
        if (slash == string::npos) break;
        path.resize(slash);
    }
}

void ReadFilters(Project& p, const fs::path& file)
{
    if (!fs::exists(file)) return;
    Xml xml(file);
    map<fs::path, string> assigned;
    for (auto group : xml.root.children("ItemGroup"))
    {
        for (auto node : group.children())
        {
            string_view tag = node.name();
            if (tag == "Filter")
            {
                AddGroup(p.filters, Utf8(RelativePath(xml.Required(node, "Include"))));
                continue;
            }
            if (tag != "ClInclude" && tag != "ClCompile") continue;
            auto path = RelativePath(xml.Required(node, "Include"));
            if (!p.files.contains(path))
            {
                cerr << Utf8(file) << ": ignoring orphan filter entry " << Utf8(path) << '\n';
                continue;
            }
            string filter = node.child_value("Filter");
            if (!filter.empty()) filter = Utf8(RelativePath(filter));
            if (!assigned.emplace(path, filter).second && assigned.at(path) != filter)
                xml.Error(node, "Multiple filters for " + Utf8(path));
            AddGroup(p.filters, filter);
            p.files.at(path) = filter;
        }
    }
}

void ReadProject(Project& p, const fs::path& file, const fs::path& props)
{
    Xml xml(file);
    set<string> types;
    for (auto group : xml.root.children("PropertyGroup"))
        for (auto type : group.children("ConfigurationType")) types.insert(type.child_value());
    if (types.size() != 1) xml.Error(xml.root, "Expected one consistent ConfigurationType");
    if (*types.begin() == "Application") p.kind = Kind::Program;
    else if (*types.begin() == "DynamicLibrary") p.kind = Kind::Library;
    else if (*types.begin() == "StaticLibrary") p.kind = Kind::Runtime;
    else xml.Error(xml.root, "Unsupported ConfigurationType");

    auto importSheet = [&](Node node) {
        string value = xml.Required(node, "Project");
        if (value.starts_with("$(")) return; // MSBuild and per-user sheets
        auto path = (file.parent_path() / RelativePath(value)).lexically_normal();
        if (path.parent_path() != props || path.extension() != ".props") return;
        xml.CheckItem(node);
        if (!fs::is_regular_file(path) || !fs::is_regular_file(fs::path(path).replace_extension(".xcconfig")))
            xml.Error(node, "Missing paired property sheet: " + value);
        p.sheets.push_back(Utf8(path.stem()));
    };
    for (auto node : xml.root.children())
    {
        string_view tag = node.name();
        if (tag == "Import") importSheet(node);
        if (tag == "ImportGroup")
            for (auto item : node.children("Import")) importSheet(item);
        if (tag == "Choose") xml.Error(node, "Unsupported MSBuild Choose");
        if (tag != "ItemGroup") continue;
        for (auto item : node.children())
        {
            string_view kind = item.name();
            if (kind != "ClCompile" && kind != "ClInclude" && kind != "ProjectReference") continue;
            xml.CheckItem(item);
            auto path = RelativePath(xml.Required(item, "Include"));
            if (!fs::is_regular_file(file.parent_path() / path))
                xml.Error(item, "Missing input " + Utf8(path));
            if (kind == "ProjectReference")
            {
                p.dependencies.push_back(Utf8((p.root / path).lexically_normal()));
                continue;
            }
            if (!p.files.emplace(path, "").second) xml.Error(item, "Duplicate file " + Utf8(path));
            if (kind == "ClCompile") p.sources.insert(path);
        }
    }
    ReadFilters(p, fs::path(file).concat(".filters"));
}
}

Solution ReadSolution(const fs::path& file)
{
    Xml xml(file, "Solution");
    Solution solution;
    solution.name = Utf8(file.stem());
    map<string, string> names;
    set<string> ids, targets;
    auto visit = [&](auto& self, Node parent, string folder) -> void {
        for (auto node : parent.children())
        {
            string_view tag = node.name();
            if (tag == "Folder")
            {
                auto name = xml.Required(node, "Name");
                if (name.size() < 3 || name.front() != '/' || name.back() != '/')
                    xml.Error(node, "Expected absolute solution folder");
                name = name.substr(1, name.size() - 2);
                AddGroup(solution.folders, name);
                self(self, node, name);
            }
            if (tag != "Project") continue;
            xml.CheckItem(node);
            auto path = RelativePath(xml.Required(node, "Path"));
            auto name = Utf8(path.stem());
            if (name == "XcodeProjGenerator") continue;
            if (name.empty() || name.find_first_of("\"&<>") != string::npos)
                xml.Error(node, "Invalid target name: " + name);
            auto& p = solution.projects.emplace_back();
            p.name = name;
            p.id = Upper(xml.Required(node, "Id"));
            if (!ids.insert(p.id).second || !targets.insert(name).second)
                xml.Error(node, "Duplicate project: " + name);
            p.folder = folder;
            p.root = path.parent_path();
            names.emplace(Utf8(path), name);
            try
            {
                ReadProject(p, file.parent_path() / path, file.parent_path() / "Props");
            }
            catch (const runtime_error& e)
            {
                xml.Error(node, name + ": " + e.what());
            }
        }
    };
    visit(visit, xml.root, "");
    for (auto& p : solution.projects)
        for (auto& dep : p.dependencies)
        {
            if (!names.contains(dep)) throw runtime_error(p.name + ": unknown reference " + dep);
            dep = names.at(dep);
        }
    return solution;
}
}
