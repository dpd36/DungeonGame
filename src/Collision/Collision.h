#pragma once
#include <SDL2/SDL.h>
#include <cmath>                 // for std::abs
#include "../Tilemap/Tilemap.h"     // for Tilemap + Tile

/**
 * AABB
 * ----
 * Simple axis-aligned bounding box used for collision detection.
 * SCRUM-11 introduced AABB math, so we define the struct here.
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
 */
bool AABBIntersect(const SDL_Rect& a, const SDL_Rect& b);

/**
 * GetPenetrationX
 * ----------------
 * Computes horizontal overlap between two rectangles.
 */
int GetPenetrationX(const SDL_Rect& a, const SDL_Rect& b);

/**
 * GetPenetrationY
 * ----------------
 * Computes vertical overlap between two rectangles.
 */
int GetPenetrationY(const SDL_Rect& a, const SDL_Rect& b);

/**
 * CheckAABBTiles
 * --------------
 * Returns true if an AABB overlaps any solid tile in the tilemap.
 */
bool CheckAABBTiles(const AABB& box, const Tilemap& map);

/**
 * ResolveTileCollisions
 * ---------------------
 * Resolves collisions between the player and solid tiles.
 */
void ResolveTileCollisions(SDL_Rect& playerRect,
                           float& velX,
                           float& velY,
                           bool& onGround,
                           const Tilemap& map);