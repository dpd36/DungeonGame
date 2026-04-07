#pragma once

#include <string>
#include <unordered_map>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace Game
{
    class TextureManager;
    struct SpriteSheet;

    /**
     * ============================================================================
     * @class SpriteDataLoader
     * @brief Converts parsed JSON sprite metadata into SpriteSheet objects.
     *
     * ARCHITECTURAL ROLE
     * ------------------
     * SpriteDataLoader is a pure converter. It performs:
     *   • JSON → SpriteSheet conversion
     *   • Texture loading via TextureManager
     *
     * It performs ZERO file I/O and ZERO path resolution.
     *
     * SystemLoader is the ONLY subsystem that:
     *   • Reads JSON files
     *   • Resolves project-relative paths to absolute paths
     *   • Determines the absolute textureRoot directory
     *   • Registers SpriteSheets in SpriteSheetCache
     *
     * RESPONSIBILITIES
     * ----------------
     *   • Validate sprite metadata JSON
     *   • Load textures (cached by TextureManager)
     *   • Construct SpriteSheet objects for each animation
     *
     * NON-RESPONSIBILITIES
     * --------------------
     *   • Does NOT read or write files
     *   • Does NOT resolve paths
     *   • Does NOT register SpriteSheets globally
     *   • Does NOT own texture memory
     *
     * ============================================================================
     */
    class SpriteDataLoader
    {
    public:
        /**
         * @brief Construct a SpriteDataLoader.
         *
         * @param tm    TextureManager used to load textures.
         * @param root  Absolute directory where sprite PNG files live.
         */
        SpriteDataLoader(TextureManager* tm, const std::string& root)
            : m_textureManager(tm), m_root(root)
        {}

        /**
         * @brief Set a prefix used to generate UNIQUE texture IDs.
         *
         * SystemLoader calls this before LoadSpriteData() to ensure
         * that each entity's textures are uniquely identified.
         *
         * Example:
         *   prefix = "1030000_"
         *   animName = "idle_south"
         *   → textureID = "1030000_idle_south"
         */
        void SetIDPrefix(const std::string& prefix);

        /**
         * @brief Convert parsed JSON → SpriteSheet map.
         *
         * @param root Parsed JSON object (provided by SystemLoader).
         *
         * @return unordered_map<string, SpriteSheet>
         *         Key   = animation name (e.g. "Idle", "Run")
         *         Value = fully constructed SpriteSheet
         *
         * @throws std::runtime_error on missing fields or texture load failure.
         */
        std::unordered_map<std::string, SpriteSheet>
        LoadSpriteData(const json& root);

    private:
        TextureManager* m_textureManager = nullptr; ///< Non-owning pointer
        std::string     m_root;                    ///< Absolute texture root
        std::string     m_idPrefix = "";           ///< Prefix for unique texture IDs
    };
} // namespace Game
