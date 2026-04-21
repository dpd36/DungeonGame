#pragma once

#include <string>

namespace Engine
{
    class FontSystem;
}

namespace Game::LoadSystemFonts
{
    /**
     * =========================================================================
     * @brief Load all engine/game fonts into the shared FontSystem.
     *
     * Parameters:
     *   assetsRoot  - Absolute path to the resolved assets root directory.
     *                 Example: "C:/Project/src/Assets"
     *
     *   fontSystem  - Reference to the global FontSystem instance.
     *
     * Returns:
     *   true  - All required fonts loaded successfully.
     *   false - One or more fonts failed to load.
     *
     * Notes:
     *   - SystemLoader resolves absolute paths; this module receives only
     *     absolute paths.
     *   - This module performs all file I/O.
     *   - No gameplay subsystem performs file I/O.
     * =========================================================================
     */
    bool Load(const std::string& assetsRoot, Engine::FontSystem& fontSystem);
}
