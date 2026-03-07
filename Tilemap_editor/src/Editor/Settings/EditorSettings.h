#pragma once

/**
 * @file EditorSettings.h
 * @brief Declares the persistent configuration system for the Tilemap Editor.
 *
 * The EditorSettings class is responsible for loading, storing, and saving
 * all editor‑level configuration that should persist between sessions.
 *
 * This includes:
 *   - Grid rendering preferences
 *   - Theme colors
 *   - Viewport zoom state
 *   - Performance toggles
 *   - (Future) ImGui layout integration
 *
 * The settings are stored in a human‑readable JSON file:
 *     Tilemap_editor/config/editor_settings.json
 *
 * This class intentionally contains NO ImGui logic and NO rendering logic.
 * It is purely a data container + serializer/deserializer.
 */

#include <string>
#include <imgui.h>
#include <nlohmann/json.hpp>

class EditorSettings
{
public:

    /* -------------------------------------------------------------
       Grid Rendering Settings
       ------------------------------------------------------------- */
    struct GridSettings
    {
        bool showGrid = true;                         ///< Whether the grid is visible.
        ImColor gridColor = ImColor(255, 255, 255, 40); ///< Grid line color (RGBA 0–255).
        float gridThickness = 1.0f;                   ///< Base line thickness.

        bool showChunkBoundaries = true;              ///< Draw chunk borders.
        ImColor chunkColor = ImColor(255, 0, 0, 80);  ///< Chunk boundary color.
        int chunkSize = 16;                           ///< Chunk dimension in tiles.

        bool zoomAffectsThickness = true;             ///< Scale line thickness with zoom.
    };

    /* -------------------------------------------------------------
       Theme Settings
       ------------------------------------------------------------- */
    struct ThemeSettings
    {
        std::string themeName = "dark";               ///< Name of the active theme.

        ImColor gridColorLight = ImColor(200, 200, 200, 40);
        ImColor gridColorDark  = ImColor(255, 255, 255, 40);
    };

    /* -------------------------------------------------------------
       Viewport Settings
       ------------------------------------------------------------- */
    struct ViewportSettings
    {
        float zoom = 1.0f;                            ///< Current zoom level.
    };

    /* -------------------------------------------------------------
       Performance Settings
       ------------------------------------------------------------- */
    struct PerformanceSettings
    {
        bool cullOffscreenGridLines = true;           ///< Skip drawing lines outside view.
        bool cacheGridLines = false;                  ///< Cache grid geometry (future).
    };

public:
    GridSettings grid;                                ///< Grid rendering configuration.
    ThemeSettings theme;                              ///< Theme and color preferences.
    ViewportSettings viewport;                        ///< Viewport state.
    PerformanceSettings performance;                  ///< Performance toggles.

    /**
     * @brief Raw text of the ImGui layout .ini file.
     *
     * This is NOT used yet, but is included for future integration
     * when we merge ImGui's layout system into the unified JSON file.
     */
    std::string imguiLayoutIni;

public:
    /* -------------------------------------------------------------
       Constructor
       ------------------------------------------------------------- */
    EditorSettings();

    /* -------------------------------------------------------------
       High‑level API (used by EditorApp)
       ------------------------------------------------------------- */
    void load();   ///< Loads settings from canonical JSON path.
    void save();   ///< Saves settings to canonical JSON path.

    /* -------------------------------------------------------------
       Low‑level API (internal helpers)
       ------------------------------------------------------------- */
    void loadFromFile(const std::string& path);
    void saveToFile(const std::string& path) const;


private:
    /* -------------------------------------------------------------
       Internal helpers
       ------------------------------------------------------------- */
    void applyDefaults();                 ///< Reset all settings to safe defaults.
    void fromJson(const nlohmann::json&); ///< Deserialize JSON → settings.
    nlohmann::json toJson() const;        ///< Serialize settings → JSON.
    std::filesystem::path settingsPath;   ///< Path to the settings JSON file.
    static ImColor colorFromJson(const nlohmann::json& arr); ///< JSON array → ImColor.
    static nlohmann::json colorToJson(const ImColor& c);     ///< ImColor → JSON array.
};
    