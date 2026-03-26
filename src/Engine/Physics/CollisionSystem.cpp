/**
 * @file CollisionSystem.cpp
 * @brief Core AABB collision detection and tilemap collision resolution.
 *
 * This module provides float‑precision AABB intersection tests, penetration
 * depth calculations, tilemap scanning, and tile‑based collision resolution
 * for physics bodies. It is used by Player, Enemy, and all future entities.
 *
 * @note 2026-03-10 (SCRUM‑130)
 *       - Migrated collision helpers from legacy engine into centralized
 *         CollisionSystem module.
 *       - Added float‑precision AABB intersection and penetration functions.
 *       - Implemented tilemap scanning using dynamic tile sizes.
 *
 * @note 2026-03-13 (SCRUM‑132)
 *       - Updated ResolveTileCollisionsFloat() to support rectangular tiles.
 *       - Added bounds clamping and out‑of‑map safety checks.
 *       - Improved horizontal collision resolution stability.
 *
 * @note 2026-03-16 (Runtime Validation Cleanup)
 *       - Added vertical pre‑sweep to prevent high‑velocity tunneling.
 *       - Corrected axis‑selection logic to use velocity direction instead of
 *         penetration depth (fixes false horizontal collisions on slopes).
 *       - Standardized AABB construction for tile boxes.
 *       - Removed all debug output and ensured pure‑logic behavior.
 *       - Prepared module for integration with upcoming ECS physics layer.
 */



#include "Engine/Physics/CollisionSystem.h"
#include <cmath>

// ============================================================================
// AABBIntersectFloat
// ----------------------------------------------------------------------------
bool AABBIntersectFloat(const AABB& a, const AABB& b)
{
    return (
        a.x < b.x + b.w &&
        a.x + a.w > b.x &&
        a.y < b.y + b.h &&
        a.y + a.h > b.y
    );
}

// ============================================================================
// GetPenetrationXFloat
// ----------------------------------------------------------------------------
float GetPenetrationXFloat(const AABB& a, const AABB& b)
{
    float leftPen  = (a.x + a.w) - b.x;
    float rightPen = (b.x + b.w) - a.x;
    return (leftPen < rightPen) ? leftPen : -rightPen;
}

// ============================================================================
// GetPenetrationYFloat
// ----------------------------------------------------------------------------
float GetPenetrationYFloat(const AABB& a, const AABB& b)
{
    float topPen    = (a.y + a.h) - b.y;
    float bottomPen = (b.y + b.h) - a.y;
    return (topPen < bottomPen) ? topPen : -bottomPen;
}

// ============================================================================
// CheckAABBTilesFloat
// ----------------------------------------------------------------------------
// PURPOSE:
//   Scan the tilemap for any solid tiles intersecting the given AABB.
//
// NOTES:
//   • Uses tileWidth/tileHeight from Tilemap (no hard‑coded sizes).
//   • Supports rectangular tiles.
// ============================================================================
bool CheckAABBTilesFloat(const AABB& box, const Tilemap& map)
{
    const float tileW = static_cast<float>(map.GetTileWidth());
    const float tileH = static_cast<float>(map.GetTileHeight());

    int leftTile   = static_cast<int>(box.x / tileW);
    int rightTile  = static_cast<int>((box.x + box.w) / tileW);
    int topTile    = static_cast<int>(box.y / tileH);
    int bottomTile = static_cast<int>((box.y + box.h) / tileH);

    for (int ty = topTile; ty <= bottomTile; ++ty)
    {
        for (int tx = leftTile; tx <= rightTile; ++tx)
        {
            if (!map.IsInBounds(tx, ty))
                continue;

            const Tile& t = map.GetTile(tx, ty);
            if (!t.isSolid)
                continue;

            AABB tileBox {
                tx * tileW,
                ty * tileH,
                tileW,
                tileH
            };

            if (AABBIntersectFloat(box, tileBox))
                return true;
        }
    }

    return false;
}

// -----------------------------------------------------------------------------
// ResolveTileCollisionsFloat
// -----------------------------------------------------------------------------
// Performs tile-based AABB collision resolution for the player.
//
// FIXES INCLUDED:
// 1. Vertical collisions are resolved based on *velocity direction*,
//    not penetration depth (prevents floor hits from being treated as horizontal).
//
// 2. A vertical sweep is performed BEFORE penetration resolution to prevent
//    tunneling when falling fast.
//
// 3. Horizontal resolution remains unchanged.
//
// 4. onGround is set ONLY when landing from above.
//
// -----------------------------------------------------------------------------
void ResolveTileCollisionsFloat(AABB& box,
                                float& velX,
                                float& velY,
                                float dt,
                                bool& onGround,
                                const Tilemap& map)
{
    onGround = false;

    const float tileW = (float)map.GetTileWidth();
    const float tileH = (float)map.GetTileHeight();

    // Compute tile scan bounds
    int leftTile   = (int)std::floor(box.x / tileW);
    int rightTile  = (int)std::floor((box.x + box.w - 0.001f) / tileW);
    int topTile    = (int)std::floor(box.y / tileH);
    int bottomTile = (int)std::floor((box.y + box.h - 0.001f) / tileH);

    // Out of map bounds → no collision
    if (rightTile < 0 || leftTile >= map.GetWidth() ||
        bottomTile < 0 || topTile >= map.GetHeight())
    {
        return;
    }

    // Clamp to map
    leftTile   = std::max(leftTile, 0);
    rightTile  = std::min(rightTile,  map.GetWidth()  - 1);
    topTile    = std::max(topTile, 0);
    bottomTile = std::min(bottomTile, map.GetHeight() - 1);

    // -------------------------------------------------------------------------
    // 1. PRE-SWEEP VERTICAL COLLISION (PREVENT TUNNELING + GROUNDED DETECTION)
    // -------------------------------------------------------------------------
    if (velY >= 0.0f) // falling OR stationary (needed for grounded detection on tile edge)
    {
        float startY = box.y;
        float endY   = box.y + (velY * dt);

        // Scan downward in tile increments
        for (float yScan = startY; yScan <= endY; yScan += tileH)
        {
            // No epsilon: include the tile row that the feet touch exactly
            int ty = (int)std::floor((yScan + box.h) / tileH);
            if (ty < 0 || ty >= map.GetHeight())
                continue;

            int txLeft  = (int)std::floor(box.x / tileW);
            int txRight = (int)std::floor((box.x + box.w - 0.001f) / tileW);

            for (int tx = txLeft; tx <= txRight; ++tx)
            {
                const Tile& tile = map.GetTile(tx, ty);
                if (!tile.isSolid)
                    continue;

                // LAND ON TILE
                box.y = ty * tileH - box.h;
                velY = 0.0f;
                onGround = true;
                return;
            }
        }
    }

    // -------------------------------------------------------------------------
    // 2. NORMAL COLLISION RESOLUTION (NOW WITH CORRECT AXIS SELECTION)
    // -------------------------------------------------------------------------
    for (int ty = topTile; ty <= bottomTile; ++ty)
    {
        for (int tx = leftTile; tx <= rightTile; ++tx)
        {
            const Tile& tile = map.GetTile(tx, ty);
            if (!tile.isSolid)
                continue;

            AABB tileBox{
                tx * tileW,
                ty * tileH,
                tileW,
                tileH
            };

            if (!AABBIntersectFloat(box, tileBox))
                continue;

            float penX = GetPenetrationXFloat(box, tileBox);
            float penY = GetPenetrationYFloat(box, tileBox);

            // -----------------------------------------------------------------
            // FIXED AXIS SELECTION:
            // Use velocity direction, NOT penetration depth.
            // -----------------------------------------------------------------
            bool resolveVertical = std::fabs(velY) >= std::fabs(velX);

            if (!resolveVertical)
            {
                // Horizontal resolution
                box.x -= penX;
                velX = 0.0f;
            }
            else
            {
                // Vertical resolution
                if (velY > 0.0f) // falling
                {
                    box.y = tileBox.y - box.h;
                    velY = 0.0f;
                    onGround = true;
                }
                else if (velY < 0.0f) // jumping upward
                {
                    box.y = tileBox.y + tileBox.h;
                    velY = 0.0f;
                }
            }
        }
    }
}
