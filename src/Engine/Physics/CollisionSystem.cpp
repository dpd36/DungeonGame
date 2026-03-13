/**
 * CollisionSystem.cpp
 * -------------
 * Implements the collision utilities declared in Collision.h.
 *
 * This file contains:
 *   - AABB intersection logic
 *   - Penetration depth calculations
 *   - Tilemap collision scanning
 *   - Player–tile collision resolution
 *
 * Context:
 * -----------------
 * These functions form the backbone of the player movement system. They
 * provide stable, predictable collision resolution using simple AABB math.
 *
 * Tile metadata (isSolid, isOneWay, isHazard, etc.) is defined in Tile.h.
 * This collision system currently only uses `isSolid`, but is designed to
 * expand as new tile types are introduced.
 */

#include "Engine/Physics/CollisionSystem.h"
#include <cmath>


static constexpr int TILE_SIZE = 32;

/**
 * AABBIntersect
 * -------------
 * Standard AABB overlap test.
 */
bool AABBIntersect(const SDL_Rect& a, const SDL_Rect& b)
{
    return (
        a.x < b.x + b.w &&
        a.x + a.w > b.x &&
        a.y < b.y + b.h &&
        a.y + a.h > b.y
    );
}

/**
 * GetPenetrationX
 * ----------------
 * Computes horizontal overlap between A and B.
 */
int GetPenetrationX(const SDL_Rect& a, const SDL_Rect& b)
{
    int leftPen  = (a.x + a.w) - b.x;
    int rightPen = (b.x + b.w) - a.x;

    return (leftPen < rightPen) ? leftPen : -rightPen;
}

/**
 * GetPenetrationY
 * ----------------
 * Computes vertical overlap between A and B.
 */
int GetPenetrationY(const SDL_Rect& a, const SDL_Rect& b)
{
    int topPen    = (a.y + a.h) - b.y;
    int bottomPen = (b.y + b.h) - a.y;

    return (topPen < bottomPen) ? topPen : -bottomPen;
}

/**
 * CheckAABBTiles
 * --------------
 * Checks if an AABB overlaps any solid tiles in the tilemap.
 */
bool CheckAABBTiles(const AABB& box, const Tilemap& map)
{
    // Convert AABB from pixels to tile indices
    int leftTile   = static_cast<int>(box.x) / TILE_SIZE;
    int rightTile  = static_cast<int>(box.x + box.w) / TILE_SIZE;
    int topTile    = static_cast<int>(box.y) / TILE_SIZE;
    int bottomTile = static_cast<int>(box.y + box.h) / TILE_SIZE;

    SDL_Rect playerRect {
        static_cast<int>(box.x),
        static_cast<int>(box.y),
        static_cast<int>(box.w),
        static_cast<int>(box.h)
    };

    for (int ty = topTile; ty <= bottomTile; ++ty) {
        for (int tx = leftTile; tx <= rightTile; ++tx) {

            if (!map.IsInBounds(tx, ty))
                continue;

            const Tile& t = map.GetTile(tx, ty);
            if (!t.isSolid)
                continue;

            SDL_Rect tileRect {
                tx * TILE_SIZE,
                ty * TILE_SIZE,
                TILE_SIZE,
                TILE_SIZE
            };

            if (AABBIntersect(playerRect, tileRect)) {
                return true;
            }
        }
    }

    return false;
}

/**
 * ResolveTileCollisions
 * ---------------------
 * Resolves collisions between a moving AABB (the player) and solid tiles.
 */
void ResolveTileCollisions(SDL_Rect& playerRect,
                           float& velX,
                           float& velY,
                           bool& onGround,
                           const Tilemap& map)
{
    onGround = false;

    // Convert player rect from pixels to tile indices
    int leftTile   = playerRect.x / TILE_SIZE;
    int rightTile  = (playerRect.x + playerRect.w) / TILE_SIZE;
    int topTile    = playerRect.y / TILE_SIZE;
    int bottomTile = (playerRect.y + playerRect.h) / TILE_SIZE;

    for (int ty = topTile; ty <= bottomTile; ++ty) {
        for (int tx = leftTile; tx <= rightTile; ++tx) {

            if (!map.IsInBounds(tx, ty))
                continue;

            const Tile& tile = map.GetTile(tx, ty);
            if (!tile.isSolid)
                continue;

            SDL_Rect tileRect {
                tx * TILE_SIZE,
                ty * TILE_SIZE,
                TILE_SIZE,
                TILE_SIZE
            };

            if (!AABBIntersect(playerRect, tileRect))
                continue;

            int penX = GetPenetrationX(playerRect, tileRect);
            int penY = GetPenetrationY(playerRect, tileRect);

            if (std::abs(penX) < std::abs(penY)) {
                // Resolve horizontally
                playerRect.x -= penX;
                velX = 0.0f;
            } else {
                // Resolve vertically
                playerRect.y -= penY;
                velY = 0.0f;

                // If we were pushed up out of the tile, we're on the ground
                if (penY > 0) {
                    onGround = true;
                }
            }
        }
    }
}
