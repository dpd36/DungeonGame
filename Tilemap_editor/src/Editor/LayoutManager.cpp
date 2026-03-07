#include "LayoutManager.h"
#include <imgui.h>
#include <filesystem>
#include <fstream>
#include <iterator>


// -------------------------------------------------------------
// Helper functions (must be above LayoutManager methods)
// -------------------------------------------------------------

/* -------------------------------------------------------------
   Read Current Layout File
------------------------------------------------------------- */
static std::string readCurrentLayoutFile(const std::filesystem::path& rootDir)
{
    auto file = rootDir / "current_layout.txt";

    if (!std::filesystem::exists(file))
        return "";

    std::ifstream in(file);
    std::string name;
    std::getline(in, name);
    return name;
}

/* -------------------------------------------------------------
   Write Current Layout File
------------------------------------------------------------- */
static void writeCurrentLayoutFile(const std::filesystem::path& rootDir, const std::string& name)
{
    auto file = rootDir / "current_layout.txt";
    std::ofstream out(file, std::ios::trunc);
    out << name;
}

//##############################################################
/* -------------------------------------------------------------
   Constructor
------------------------------------------------------------- */
LayoutManager::LayoutManager()
{
    std::filesystem::path base = std::filesystem::path(__FILE__).parent_path();
    base = base.parent_path().parent_path(); // src/Editor → Tilemap_editor

    rootDir = base / "config" / "layouts";
    layoutsDir = rootDir;

    if (!std::filesystem::exists(layoutsDir))
        std::filesystem::create_directories(layoutsDir);
}



/* -------------------------------------------------------------
   Initialization
------------------------------------------------------------- */
void LayoutManager::initialize()
{
    std::string last = readCurrentLayoutFile(rootDir);

    if (!last.empty() && layoutExists(last))
    {
        loadLayout(last);
        currentLayout = last;
    }
    else
    {
        loadDefaultLayout();
        currentLayout = "default";
    }
}

/* -------------------------------------------------------------
   List Layouts
------------------------------------------------------------- */
std::vector<std::string> LayoutManager::listLayouts() const
{
    std::vector<std::string> result;

    if (!std::filesystem::exists(layoutsDir))
        return result;

    for (auto& entry : std::filesystem::directory_iterator(layoutsDir))
    {
        if (entry.is_regular_file())
        {
            auto path = entry.path();
            if (path.extension() == ".ini")
                result.push_back(path.stem().string());
        }
    }

    return result;
}

/* -------------------------------------------------------------
   Layout Exists
------------------------------------------------------------- */
bool LayoutManager::layoutExists(const std::string& name) const
{
    auto path = layoutsDir / (name + ".ini");
    return std::filesystem::exists(path);
}

std::string LayoutManager::getCurrentLayout() const
{
    return currentLayout;
}

/* -------------------------------------------------------------
   Save Layout As
------------------------------------------------------------- */
void LayoutManager::saveLayoutAs(const std::string& name, bool overwrite)
{
    if (!std::filesystem::exists(layoutsDir))
        std::filesystem::create_directories(layoutsDir);

    auto path = layoutsDir / (name + ".ini");

    if (!overwrite && std::filesystem::exists(path))
        return;

    size_t size = 0;
    const char* ini = ImGui::SaveIniSettingsToMemory(&size);

    std::ofstream file(path, std::ios::binary);
    file.write(ini, size);

    currentLayout = name;
    writeCurrentLayoutFile(rootDir, name);
}

/* -------------------------------------------------------------
   Load Layout
------------------------------------------------------------- */
void LayoutManager::loadLayout(const std::string& name)
{
    auto path = layoutsDir / (name + ".ini");

    if (!std::filesystem::exists(path))
        return;

    std::ifstream file(path);
    std::string ini((std::istreambuf_iterator<char>(file)),
                     std::istreambuf_iterator<char>());

    ImGui::LoadIniSettingsFromMemory(ini.c_str());

    currentLayout = name;
    writeCurrentLayoutFile(rootDir, name);
}

/* -------------------------------------------------------------
   Load Default Layout
------------------------------------------------------------- */
void LayoutManager::loadDefaultLayout()
{
    auto path = rootDir / "config" / "default_editor_layout.ini";

    if (std::filesystem::exists(path))
    {
        std::ifstream file(path);
        std::string ini((std::istreambuf_iterator<char>(file)),
                         std::istreambuf_iterator<char>());

        ImGui::LoadIniSettingsFromMemory(ini.c_str());
    }
    else
    {
        // If no default exists, reset to empty layout
        ImGui::LoadIniSettingsFromMemory("");
    }

    currentLayout = "default";
}

/* -------------------------------------------------------------
   Rename Layout
------------------------------------------------------------- */
void LayoutManager::renameLayout(const std::string& oldName, const std::string& newName)
{
    auto oldPath = layoutsDir / (oldName + ".ini");
    auto newPath = layoutsDir / (newName + ".ini");

    if (std::filesystem::exists(oldPath))
        std::filesystem::rename(oldPath, newPath);

    if (currentLayout == oldName)
        currentLayout = newName;
}

/* -------------------------------------------------------------
   Delete Layout
------------------------------------------------------------- */
void LayoutManager::deleteLayout(const std::string& name)
{
    auto path = layoutsDir / (name + ".ini");

    if (std::filesystem::exists(path))
        std::filesystem::remove(path);

    if (currentLayout == name)
        currentLayout = "default";
}

