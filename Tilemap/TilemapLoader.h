/**
 * TilemapLoader.h
 * ---------------
 * Declares the TilemapLoader class, which provides functions for constructing
 * Tilemap objects. This abstraction allows the engine to load maps from
 * various sources (files, procedural generation, test maps).
 *
 * SCRUM-64 introduces tile collision metadata, so this loader is the first
 * system that assigns collision properties to tiles.
 */

#pragma once
#include "Tilemap.h"

class TilemapLoader {
public:

    /**
     * LoadTestMap()
     * -------------
     * Creates a simple hardcoded tilemap for testing collision behavior.
     * This is a temporary solution until real map loading is implemented.
     */
    static Tilemap LoadTestMap();
};