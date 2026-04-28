/**
 * ============================================================================
 * @file LoadSystemFonts.cpp
 * @brief Loader module for engine/game font assets.
 *
 * OVERVIEW
 * --------
 * LoadSystemFonts loads all engine-level and game-level fonts into the shared
 * FontSystem. SystemLoader resolves absolute paths; this module receives only
 * absolute roots and appends filenames.
 *
 * ARCHITECTURAL INVARIANTS
 * ------------------------
 * - SystemLoader resolves absolute paths.
 * - Loader modules receive absolute roots only.
 * - Loader modules append *filenames only*, never directories.
 * - No gameplay subsystem performs file I/O.
 * - FontSystem owns all loaded fonts and their lifetime.
 *
 * DIRECTORY STRUCTURE
 * --------------------
 * Fonts must live under:
 *
 *     <metadataRoot>/Fonts/
 *
 * Example:
 *     src/Assets/Fonts/Groovy Pixel Demo.ttf
 *
 * This module does NOT perform directory traversal or path resolution.
 * SystemLoader must pass the fully resolved <metadataRoot>/Fonts directory.
 *
 * ============================================================================
 */

#include "Game/System/SystemLoader/LoadSystemFonts.h"
#include "Engine/Rendering/FontSystem.h"
#include "Engine/Core/Logging/Log.h"
#include "Engine/Paths.h"

#include <string>

namespace Game::LoadSystemFonts
{
    bool Load(const std::string& fontsRoot, Engine::FontSystem& fontSystem)
    {
        // SystemLoader already passed: <absolute>/src/Assets/Fonts
        // Loader modules append *filenames only*.
        const std::string defaultFontPath = JoinPath(fontsRoot, "Groovy Pixel Demo.ttf");
        const std::string hudFontPath = JoinPath(fontsRoot, "AcadianRunes.ttf");

        Log::Info("SystemLoader",
                  "Loading UI fonts from '%s'",
                  defaultFontPath.c_str());

        bool ok = true;

        // Default UI font
        if (!fontSystem.LoadFont("default", defaultFontPath, 25))
        {
            Log::Error("SystemLoader",
                       "Failed to load 'default' font from '%s'",
                       defaultFontPath.c_str());
            ok = false;
        }

        // HUD font
        if (!fontSystem.LoadFont("hud", hudFontPath, 18))
        {
            Log::Error("SystemLoader",
                    "Failed to load 'hud' font from '%s'",
                    defaultFontPath.c_str());
            ok = false;
        }

        // Title font
        if (!fontSystem.LoadFont("title", defaultFontPath, 66))
        {
            Log::Error("SystemLoader",
                       "Failed to load 'title' font from '%s'",
                       defaultFontPath.c_str());
            ok = false;
        }

        // Times New Roman (used in settings slider value, etc.)
        const std::string timesFontPath = JoinPath(fontsRoot, "times.ttf");
        if (!fontSystem.LoadFont("times", timesFontPath, 24))
        {
            Log::Error("SystemLoader",
                       "Failed to load 'times' font from '%s'",
                       timesFontPath.c_str());
            ok = false;
        }

        if (!fontSystem.LoadFont("times_lg", timesFontPath, 32))
        {
            Log::Error("SystemLoader",
                       "Failed to load 'times_lg' font from '%s'",
                       timesFontPath.c_str());
            ok = false;
        }

        return ok;
    }
}
