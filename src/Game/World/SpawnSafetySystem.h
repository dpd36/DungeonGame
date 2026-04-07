#pragma once



namespace Game
{
    struct SpawnTile
    {
        int x;
        int y;
    };

    class Tilemap;
    class Tileset;

    /**
     * ============================================================================
     * @class SpawnSafetySystem
     * @brief Ensures entity spawn positions are valid and safe.
     *
     * OVERVIEW
     * --------
     * This system:
     *   • Checks tile safety across ALL layers
     *   • Rejects solid, breakable, hazardous, or locked‑door tiles
     *   • Searches outward for the nearest safe tile (BFS)
     *   • Converts tile coordinates → world coordinates
     *   • Produces a corrected world‑space spawn position
     *
     * This system is fully aligned with the BFS walkability rules.
     * ============================================================================
     */
    class SpawnSafetySystem
    {
    public:

        /**
         * @brief Checks whether a world‑space position is safe for spawning.
         *
         * Evaluates ALL layers at the tile position.
         *
         * @param worldX   World‑space X coordinate
         * @param worldY   World‑space Y coordinate
         * @param map      Tilemap containing layers + tile IDs
         * @param tileset  Tileset metadata
         *
         * @return true if the tile is safe for spawning
         */
        bool IsWorldPositionSafe(float worldX,
                                 float worldY,
                                 const Tilemap& map,
                                 const Tileset& tileset) const;

        /**
         * @brief Finds the nearest safe tile using BFS.
         *
         * If the desired spawn tile is unsafe (inside a wall, hazard, etc.),
         * this function searches outward until it finds a valid tile.
         *
         * @param worldX   Desired world‑space X
         * @param worldY   Desired world‑space Y
         * @param map      Tilemap to search
         * @param tileset  Tileset metadata
         *
         * @return Int2 tile coordinate of the nearest safe tile
         */
        SpawnTile FindNearestSafeTile(float worldX,
                              float worldY,
                              const Tilemap& map,
                              const Tileset& tileset) const;

        /**
         * @brief Converts a tile coordinate to the center of that tile in world space.
         *
         * @param map   Tilemap for tile dimensions
         * @param tile  Tile coordinate
         *
         * @return Float2 world‑space center of the tile
         */
        void TileToWorldCenter(const Tilemap& map,
                       const SpawnTile& tile,
                       float& outX,
                       float& outY) const;

        /**
         * @brief High‑level API: returns a corrected safe spawn position.
         *
         * Steps:
         *   1. Resolve tileset from map.tilesetId
         *   2. Find nearest safe tile
         *   3. Convert tile → world center
         *
         * @param desiredX  Desired world‑space X
         * @param desiredY  Desired world‑space Y
         * @param map       Tilemap containing tile data
         *
         * @return Float2 safe world‑space spawn position
         */
        void GetSafeSpawnPosition(float desiredX,
                          float desiredY,
                          const Tilemap& map,
                          float& outX,
                          float& outY) const;
    };
} // namespace Game
