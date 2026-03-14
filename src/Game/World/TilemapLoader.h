/**
 * TilemapLoader.h
 * ---------------
 * Declares the TilemapLoader class, responsible for constructing Tilemap
 * instances from various sources (hardcoded test maps, JSON files, TMX maps,
 * procedural generation, etc.).
 *
 * Context:
 * -----------------
 * Introduces tile‑level collision metadata (solid tiles, one‑way
 * platforms, hazards, ladders, slopes, breakable tiles). This loader is the
 * first system that assigns these properties to Tile objects.
 *
 * The loader currently provides a simple hardcoded test map used for:
 *   - Validating the collision system (AABB resolution)
 *   - Testing player movement and physics
 *   - Demonstrating how tile metadata should be initialized
 *
 * Future Expansion:
 * -----------------
 * This loader is intentionally minimal. It is designed to be replaced or
 * extended with:
 *   - JSON‑based map loading
 *   - TMX (Tiled Editor) map loading
 *   - Multi‑layer tilemaps (background, collision, decoration)
 *   - Procedural generation systems
 *   - Custom tile property parsing
 *
 * Design Goals:
 * -------------
 *   - Provide a clean abstraction for map construction.
 *   - Keep Tilemap creation logic separate from gameplay systems.
 *   - Ensure all tile metadata fields are initialized consistently.
 */

#pragma once
#include "Game/World/Tilemap.h"

/*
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
     *   - Validate collision resolution (SCRUM‑11).
     *   - Provide a stable environment for player movement testing.
     *   - Demonstrate how tile metadata should be assigned.
     *
     * Returns:
     *   A fully initialized Tilemap object.
     */
/*
    static Tilemap LoadTestMap();
};

*/