/**
 * @file EditorSettings.cpp
 * @brief Implements the persistent configuration system for the Tilemap Editor.
 */

#include "EditorSettings.h"
#include <fstream>
#include <iostream>
#include <filesystem>

/* -------------------------------------------------------------
   Constructor
------------------------------------------------------------- */

EditorSettings::EditorSettings()
{
    // Always start with safe defaults.
    applyDefaults();

    // ---------------------------------------------------------
    // Correct, repo-root anchored settings path
    // ---------------------------------------------------------
    settingsPath =
        std::filesystem::path(__FILE__)      // .../src/Editor/Settings/EditorSettings.cpp
            .parent_path()                   // .../src/Editor/Settings
            .parent_path()                   // .../src/Editor
            .parent_path()                   // .../src
            .parent_path()                   // .../Tilemap_editor
            / "config"
            / "editor_settings.json";

    std::filesystem::create_directories(settingsPath.parent_path());
}


/* -------------------------------------------------------------
   High-level load/save API
------------------------------------------------------------- */

void EditorSettings::load()
{
    loadFromFile(settingsPath.string());
}

void EditorSettings::save()
{
    saveToFile(settingsPath.string());
}


/* -------------------------------------------------------------
   Load settings from JSON file
------------------------------------------------------------- */

void EditorSettings::loadFromFile(const std::string& path)
{
    std::ifstream file(path);
    if (!file.is_open())
    {
        std::cerr << "[EditorSettings] No settings file found at: "
                  << path << " — using defaults.\n";
        return;
    }

    try
    {
        nlohmann::json j;
        file >> j;
        fromJson(j);
    }
    catch (const std::exception& e)
    {
        std::cerr << "[EditorSettings] Failed to parse settings file: "
                  << e.what() << "\nUsing defaults.\n";
        applyDefaults();
    }
}


/* -------------------------------------------------------------
   Save settings to JSON file
------------------------------------------------------------- */

void EditorSettings::saveToFile(const std::string& path) const
{
    std::filesystem::create_directories(
        std::filesystem::path(path).parent_path());

    std::ofstream file(path);
    if (!file.is_open())
    {
        std::cerr << "[EditorSettings] ERROR: Could not write settings file: "
                  << path << "\n";
        return;
    }

    file << toJson().dump(4);
}


/* -------------------------------------------------------------
   Apply default settings
------------------------------------------------------------- */

void EditorSettings::applyDefaults()
{
    grid = GridSettings{};
    theme = ThemeSettings{};
    viewport = ViewportSettings{};
    performance = PerformanceSettings{};
    imguiLayoutIni.clear();
}


/* -------------------------------------------------------------
   Deserialize JSON → Settings
------------------------------------------------------------- */

void EditorSettings::fromJson(const nlohmann::json& j)
{
    if (j.contains("grid"))
    {
        const auto& g = j["grid"];
        grid.showGrid = g.value("showGrid", true);
        grid.gridColor = colorFromJson(g["gridColor"]);
        grid.gridThickness = g.value("gridThickness", 1.0f);

        grid.showChunkBoundaries = g.value("showChunkBoundaries", true);
        grid.chunkColor = colorFromJson(g["chunkColor"]);
        grid.chunkSize = g.value("chunkSize", 16);

        grid.zoomAffectsThickness = g.value("zoomAffectsThickness", true);
    }

    if (j.contains("theme"))
    {
        const auto& t = j["theme"];
        theme.themeName = t.value("themeName", "dark");
        theme.gridColorLight = colorFromJson(t["gridColorLight"]);
        theme.gridColorDark  = colorFromJson(t["gridColorDark"]);
    }

    if (j.contains("viewport"))
    {
        viewport.zoom = j["viewport"].value("zoom", 1.0f);
    }

    if (j.contains("performance"))
    {
        const auto& p = j["performance"];
        performance.cullOffscreenGridLines = p.value("cullOffscreenGridLines", true);
        performance.cacheGridLines = p.value("cacheGridLines", false);
    }

    if (j.contains("imguiLayoutIni"))
    {
        imguiLayoutIni = j["imguiLayoutIni"].get<std::string>();
    }
}


/* -------------------------------------------------------------
   Serialize Settings → JSON
------------------------------------------------------------- */

nlohmann::json EditorSettings::toJson() const
{
    nlohmann::json j;

    j["grid"] = {
        {"showGrid", grid.showGrid},
        {"gridColor", colorToJson(grid.gridColor)},
        {"gridThickness", grid.gridThickness},
        {"showChunkBoundaries", grid.showChunkBoundaries},
        {"chunkColor", colorToJson(grid.chunkColor)},
        {"chunkSize", grid.chunkSize},
        {"zoomAffectsThickness", grid.zoomAffectsThickness}
    };

    j["theme"] = {
        {"themeName", theme.themeName},
        {"gridColorLight", colorToJson(theme.gridColorLight)},
        {"gridColorDark",  colorToJson(theme.gridColorDark)}
    };

    j["viewport"] = {
        {"zoom", viewport.zoom}
    };

    j["performance"] = {
        {"cullOffscreenGridLines", performance.cullOffscreenGridLines},
        {"cacheGridLines", performance.cacheGridLines}
    };

    j["imguiLayoutIni"] = imguiLayoutIni;

    return j;
}


/* -------------------------------------------------------------
   Helpers: ImColor <-> JSON
------------------------------------------------------------- */

ImColor EditorSettings::colorFromJson(const nlohmann::json& arr)
{
    if (!arr.is_array() || arr.size() != 4)
        return ImColor(255, 0, 255, 255);

    return ImColor(
        arr[0].get<int>(),
        arr[1].get<int>(),
        arr[2].get<int>(),
        arr[3].get<int>()
    );
}

nlohmann::json EditorSettings::colorToJson(const ImColor& c)
{
    return nlohmann::json::array({
        static_cast<int>(c.Value.x * 255),
        static_cast<int>(c.Value.y * 255),
        static_cast<int>(c.Value.z * 255),
        static_cast<int>(c.Value.w * 255)
    });
}
