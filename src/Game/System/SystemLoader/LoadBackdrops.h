#pragma once

/**
 * ============================================================================
 * @file LoadBackdrops.h
 * @brief SystemLoader module for loading BackdropRegistry.json into runtime.
 *
 * OVERVIEW
 * --------
 * LoadBackdrops is responsible for parsing BackdropRegistry.json and
 * registering all backdrop stack definitions into BackdropRegistry.
 *
 * This loader is part of the SystemLoader layer and performs:
 *   • File I/O (JSON read)
 *   • Schema validation
 *   • Construction of BackdropStackDefinition objects
 *   • Registration into BackdropRegistry
 *
 * ARCHITECTURAL ROLE
 * ------------------
 * LoadBackdrops is the ONLY system allowed to:
 *   • Read BackdropRegistry.json from disk
 *   • Parse backdrop stack definitions
 *
 * It does NOT:
 *   • Perform rendering
 *   • Access SDL or GPU resources
 *   • Resolve textures (TextureManager handles that)
 *   • Apply backdrops to the world (GameLoader / WorldGrid do that)
 *
 * DATA FLOW
 * ---------
 * BackdropRegistry.json
 *        ↓
 * LoadBackdrops
 *        ↓
 * BackdropRegistry (runtime cache)
 *        ↓
 * BackdropRenderer (render-time usage)
 *
 * INVARIANTS
 * ----------
 * • All backdrop IDs are numeric (BTTTLL format)
 * • Each backdrop defines one or more layers
 * • Each layer must define:
 *     - texture
 *     - mode (cover, tile_x, tile_xy)
 *     - parallax values
 *
 * ERROR HANDLING
 * --------------
 * • Invalid JSON → throws std::runtime_error
 * • Missing required fields → throws std::runtime_error
 * • Duplicate backdrop IDs → rejected at registry level
 *
 * ============================================================================
 */

#include <string>

namespace Game
{
    class TextureManager;

    class LoadBackdrops
    {
    public:
        static bool Load(const std::string& filePath, TextureManager& tm);
    };
}