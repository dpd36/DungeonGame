#pragma once
#include <cmath>
#include "Game/World/Tilemap.h"

/**
 * CollisionSystem.h
 * -----------------
 * Core collision utilities for the engine.
 *
 * This module provides:
 *   - AABB intersection tests (float‑based)
 *   - Penetration depth calculations
 *   - Tilemap collision scanning
 *   - Player–tile collision resolution
 *
 * Design Goals:
 *   - Keep collision math simple, stable, and deterministic
 *   - Use float‑based AABBs for physics accuracy
 *   - Avoid SDL_Rect in physics/collision (rendering only)
 *   - Provide a single source of truth for all collision logic
 *
 * Tile metadata (solid, one‑way, hazard, ladder, slope, breakable)
 * is defined in Tile.h. Currently only `isSolid` is used.
 */

/**
 * AABB
 * ----
 * Axis‑aligned bounding box in world‑space (float‑based).
 *
 * Fields:
 *   x, y  - top‑left corner in world units
 *   w, h  - width and height in world units
 *
 * Used by:
 *   - Player physics
 *   - Enemy physics
 *   - Tilemap collision
 *   - Hitbox/attack collision
 */
struct AABB {
    float x;
    float y;
    float w;
    float h;
};

/**
 * AABBIntersectFloat
 * ------------------
 * Returns true if two float‑based AABBs overlap.
 *
 * This is the standard AABB overlap test used in most 2D engines.
 */
bool AABBIntersectFloat(const AABB& a, const AABB& b);

/**
 * GetPenetrationXFloat
 * --------------------
 * Computes horizontal penetration depth between two AABBs.
 *
 * Returns:
 *   Positive value → push A left
 *   Negative value → push A right
 */
float GetPenetrationXFloat(const AABB& a, const AABB& b);

/**
 * GetPenetrationYFloat
 * --------------------
 * Computes vertical penetration depth between two AABBs.
 *
 * Returns:
 *   Positive value → push A up
 *   Negative value → push A down
 */
float GetPenetrationYFloat(const AABB& a, const AABB& b);

/**
 * CheckAABBTilesFloat
 * -------------------
 * Returns true if an AABB overlaps any *solid* tile in the tilemap.
 *
 * Used for:
 *   - Predictive collision checks
 *   - Movement validation
 *   - Trigger/zone detection
 */
bool CheckAABBTilesFloat(const AABB& box, const Tilemap& map);

/**
 * ResolveTileCollisionsFloat
 * --------------------------
 * Resolves collisions between a moving AABB (player/enemy) and solid tiles.
 *
 * Responsibilities:
 *   - Detect overlap with solid tiles
 *   - Compute penetration depth
 *   - Resolve smallest penetration axis first (stable physics)
 *   - Zero out velocity on collision
 *   - Set `onGround = true` when landing on a tile
 *
 * Parameters:
 *   box       : AABB representing the object's bounding box (modified)
 *   velX      : horizontal velocity (modified if collision occurs)
 *   velY      : vertical velocity (modified if collision occurs)
 *   onGround  : output flag set to true if object is standing on a tile
 *   map       : Tilemap containing collision metadata
 */
void ResolveTileCollisionsFloat(AABB& box,
                                float& velX,
                                float& velY,
                                float dt,
                                bool& onGround,
                                const Tilemap& map);
