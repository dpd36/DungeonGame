#pragma once
#include "Game/World/Tilemap.h"

/**
 * TilemapLoader.h
 * ---------------
 * Declares the TilemapLoader class, responsible for constructing Tilemap
 * instances from various sources (hardcoded test maps, JSON files, TMX maps,
 * procedural generation, etc.).
 *
 * Context:
 * --------
 * This loader is the first system that assigns tile‑level metadata:
 *   - Solid tiles
 *   - One‑way platforms
 *   - Hazards
 *   - Ladders
 *   - Slopes
 *   - Breakable tiles
 *
 * The current implementation provides a simple hardcoded test map used for:
 *   - Validating collision resolution (SCRUM‑11)
 *   - Testing player movement and physics
 *   - Demonstrating correct Tile metadata initialization
 *
 * Future Expansion:
 * -----------------
 * This loader is intentionally minimal and will be extended with:
 *   - JSON‑based map loading
 *   - TMX (Tiled Editor) map loading
 *   - Multi‑layer tilemaps (background, collision, decoration)
 *   - Procedural generation
 *   - Custom tile property parsing
 *
 * Design Goals:
 * -------------
 *   - Keep Tilemap creation logic isolated from gameplay systems.
 *   - Ensure all Tile metadata fields are initialized consistently.
 *   - Provide a stable foundation for editor integration (SCRUM‑96).
 */

class TilemapLoader {
public:

    /**
     * LoadTestMap()
     * -------------
     * Creates a simple 10×10 tilemap for early engine testing.
     *
     * Behavior:
     *   - Border tiles are solid walls.
     *   - Interior tiles are empty (non‑solid).
     *   - All forward‑compatible metadata fields (hazard, ladder, slope,
     *     breakable) are initialized to safe defaults.
     *
     * Purpose:
     *   - Validate collision resolution.
     *   - Provide a stable environment for player movement testing.
     *   - Demonstrate correct Tile metadata initialization.
     *
     * Returns:
     *   A fully initialized Tilemap object.
     */
    static Tilemap LoadTestMap();
};
