/**
 * CollisionSystem.h
 * -----------
 * Declares collision utilities used by the engine, including:
 *   - AABB intersection tests
 *   - Penetration depth calculations
 *   - Tilemap collision scanning
 *   - Player–tile collision resolution
 *
 * Context:
 * -----------------
 * Introduced the AABB (Axis‑Aligned Bounding Box) collision system.
 * This header defines the core math and functions used by:
 *   - Player movement
 *   - Tilemap collision detection
 *   - Physics integration
 *
 * Expand tile metadata (solid, one‑way, hazard, ladder, slope,
 * breakable). The collision system currently only uses `isSolid`, but the
 * architecture is ready for future expansion.
 *
 * Design Goals:
 * -------------
 *   - Keep collision math simple, predictable, and stable.
 *   - Avoid unnecessary allocations or complex geometry.
 *   - Provide reusable utilities for all engine systems.
 */

#pragma once
#include <SDL.h>
#include <cmath>                 // for std::abs
#include "../Tilemap/Tilemap.h"  // for Tilemap + Tile


/**
 * AABB
 * ----
 * Simple axis‑aligned bounding box used for collision detection.
 *
 * Fields:
 *   x, y  - top‑left corner (in tile units or world units)
 *   w, h  - width and height
 *
 * SCRUM‑11 introduced this struct to unify collision math across the engine.
 */
struct AABB {
    float x;
    float y;
    float w;
    float h;
};


/**
 * AABBIntersect
 * -------------
 * Returns true if two rectangles overlap.
 *
 * This is the standard AABB overlap test used in most 2D engines.
 */
bool AABBIntersect(const SDL_Rect& a, const SDL_Rect& b);


/**
 * GetPenetrationX
 * ----------------
 * Computes horizontal overlap between two rectangles.
 *
 * Returns:
 *   Positive value → push A left
 *   Negative value → push A right
 *
 * Used by ResolveTileCollisions() to separate overlapping objects.
 */
int GetPenetrationX(const SDL_Rect& a, const SDL_Rect& b);


/**
 * GetPenetrationY
 * ----------------
 * Computes vertical overlap between two rectangles.
 *
 * Returns:
 *   Positive value → push A up
 *   Negative value → push A down
 *
 * Used by ResolveTileCollisions() to determine ground contact.
 */
int GetPenetrationY(const SDL_Rect& a, const SDL_Rect& b);


/**
 * CheckAABBTiles
 * --------------
 * Returns true if an AABB overlaps any *solid* tile in the tilemap.
 *
 * This is a lightweight boolean check used for:
 *   - Predictive collision tests
 *   - Movement validation
 *   - Trigger checks
 */
bool CheckAABBTiles(const AABB& box, const Tilemap& map);


/**
 * ResolveTileCollisions
 * ---------------------
 * Resolves collisions between a moving AABB (the player) and solid tiles.
 *
 * Responsibilities:
 *   - Detect overlap with solid tiles
 *   - Compute penetration depth
 *   - Resolve the smallest penetration axis first (stable physics)
 *   - Zero out velocity on collision
 *   - Set `onGround = true` when landing on a tile
 *
 * Parameters:
 *   playerRect : SDL_Rect representing the player's bounding box
 *   velX       : horizontal velocity (modified if collision occurs)
 *   velY       : vertical velocity (modified if collision occurs)
 *   onGround   : output flag set to true if the player is standing on a tile
 *   map        : the Tilemap containing collision metadata
 */
void ResolveTileCollisions(SDL_Rect& playerRect,
                           float& velX,
                           float& velY,
                           bool& onGround,
                           const Tilemap& map);
