#include "LayoutManager.h"
#include <imgui.h>
#include <filesystem>
#include <fstream>
#include <iterator>

LayoutManager::LayoutManager()
{
    rootDir = std::filesystem::current_path();
    layoutsDir = rootDir / "config" / "layouts";

    if (!std::filesystem::exists(layoutsDir))
        std::filesystem::create_directories(layoutsDir);
}

void LayoutManager::initialize()
{
    loadDefaultLayout();
}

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

bool LayoutManager::layoutExists(const std::string& name) const
{
    auto path = layoutsDir / (name + ".ini");
    return std::filesystem::exists(path);
}

std::string LayoutManager::getCurrentLayout() const
{
    return currentLayout;
}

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
}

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
}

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

void LayoutManager::renameLayout(const std::string& oldName, const std::string& newName)
{
    auto oldPath = layoutsDir / (oldName + ".ini");
    auto newPath = layoutsDir / (newName + ".ini");

    if (std::filesystem::exists(oldPath))
        std::filesystem::rename(oldPath, newPath);

    if (currentLayout == oldName)
        currentLayout = newName;
}

void LayoutManager::deleteLayout(const std::string& name)
{
    auto path = layoutsDir / (name + ".ini");

    if (std::filesystem::exists(path))
        std::filesystem::remove(path);

    if (currentLayout == name)
        currentLayout = "default";
}


