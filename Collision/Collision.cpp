#include "Collision.h"

/*
    AABBIntersect
    -------------
    Standard AABB overlap test.

    Two rectangles overlap if:
        - A's left edge is left of B's right edge
        - A's right edge is right of B's left edge
        - A's top edge is above B's bottom edge
        - A's bottom edge is below B's top edge

    If ALL FOUR are true → the rectangles overlap.
*/
bool AABBIntersect(const SDL_Rect& a, const SDL_Rect& b)
{
    return (
        a.x < b.x + b.w &&        // A's left is left of B's right
        a.x + a.w > b.x &&        // A's right is right of B's left
        a.y < b.y + b.h &&        // A's top is above B's bottom
        a.y + a.h > b.y           // A's bottom is below B's top
    );
}

/*
    GetPenetrationX
    ----------------
    Computes horizontal overlap between A and B.

    Example:
        If A is to the LEFT of B and overlaps:
            leftPen = (A.right) - (B.left)

        If A is to the RIGHT of B and overlaps:
            rightPen = (B.right) - (A.left)

    We return whichever penetration is smaller in magnitude.
    This ensures the correction moves A the *shortest* distance
    needed to separate the rectangles.
*/
int GetPenetrationX(const SDL_Rect& a, const SDL_Rect& b)
{
    // How far A has pushed into B from the left side
    int leftPen  = (a.x + a.w) - b.x;

    // How far A has pushed into B from the right side
    int rightPen = (b.x + b.w) - a.x;

    // Choose the smaller correction:
    //   - If leftPen < rightPen → push A left (positive)
    //   - Else → push A right (negative)
    return (leftPen < rightPen) ? leftPen : -rightPen;
}

/*
    GetPenetrationY
    ----------------
    Same logic as GetPenetrationX, but for vertical overlap.

    Example:
        If A is ABOVE B and overlaps:
            topPen = (A.bottom) - (B.top)

        If A is BELOW B and overlaps:
            bottomPen = (B.bottom) - (A.top)

    Again, we return the smallest correction so the player
    snaps cleanly to the floor/ceiling without jitter.
*/
int GetPenetrationY(const SDL_Rect& a, const SDL_Rect& b)
{
    // A is above B → penetration downward
    int topPen    = (a.y + a.h) - b.y;

    // A is below B → penetration upward
    int bottomPen = (b.y + b.h) - a.y;

    // Choose the smaller correction:
    //   - If topPen < bottomPen → push A up (positive)
    //   - Else → push A down (negative)
    return (topPen < bottomPen) ? topPen : -bottomPen;
}

// Checks if an AABB collides with any solid tiles in the tilemap
bool CheckAABBTiles(const AABB& box, const Tilemap& map)
{
    // Convert AABB bounds to tile coordinates
    int left   = static_cast<int>(box.x);
    int right  = static_cast<int>(box.x + box.w);
    int top    = static_cast<int>(box.y);
    int bottom = static_cast<int>(box.y + box.h);

    bool hit = false;

    // Loop through all tiles the AABB overlaps
    for (int ty = top; ty <= bottom; ty++) {
        for (int tx = left; tx <= right; tx++) {

            if (!map.IsInBounds(tx, ty))
                continue;

            const Tile& t = map.GetTile(tx, ty);

            if (!t.isSolid)
                continue;

            // Build a tile AABB
            SDL_Rect tileRect;
            tileRect.x = tx;
            tileRect.y = ty;
            tileRect.w = 1;
            tileRect.h = 1;

            // Build player AABB as SDL_Rect
            SDL_Rect playerRect;
            playerRect.x = static_cast<int>(box.x);
            playerRect.y = static_cast<int>(box.y);
            playerRect.w = static_cast<int>(box.w);
            playerRect.h = static_cast<int>(box.h);

            if (AABBIntersect(playerRect, tileRect)) {
                hit = true;
            }
        }
    }

    return hit;
}

/**
 * ResolveTileCollisions
 * ---------------------
 * Resolves collisions between a moving AABB (the player) and solid tiles
 * in the Tilemap. This function:
 *
 *   1. Converts the player's AABB into tile coordinates
 *   2. Checks all tiles the player overlaps
 *   3. Uses AABBIntersect + penetration depth to resolve overlap
 *   4. Separates horizontal and vertical resolution for stability
 *   5. Sets onGround = true when landing on a solid tile
 *
 * Parameters:
 *   playerRect : SDL_Rect representing the player's bounding box
 *   velX       : horizontal velocity (modified if collision occurs)
 *   velY       : vertical velocity (modified if collision occurs)
 *   onGround   : output flag set to true if the player is standing on a tile
 *   map        : the Tilemap containing collision metadata
 */
void ResolveTileCollisions(SDL_Rect& playerRect, float& velX, float& velY, bool& onGround, const Tilemap& map)
{
    onGround = false;

    // Convert AABB bounds to tile coordinates
    int left   = playerRect.x;
    int right  = playerRect.x + playerRect.w;
    int top    = playerRect.y;
    int bottom = playerRect.y + playerRect.h;

    // Convert pixel coords → tile coords (1 tile = 1 unit in your test map)
    int tileLeft   = left;
    int tileRight  = right;
    int tileTop    = top;
    int tileBottom = bottom;

    // Loop through all tiles the player overlaps
    for (int ty = tileTop; ty <= tileBottom; ty++) {
        for (int tx = tileLeft; tx <= tileRight; tx++) {

            if (!map.IsInBounds(tx, ty))
                continue;

            const Tile& tile = map.GetTile(tx, ty);

            if (!tile.isSolid)
                continue;

            // Build tile AABB
            SDL_Rect tileRect;
            tileRect.x = tx;
            tileRect.y = ty;
            tileRect.w = 1;
            tileRect.h = 1;

            // Check overlap
            if (!AABBIntersect(playerRect, tileRect))
                continue;

            // Compute penetration
            int penX = GetPenetrationX(playerRect, tileRect);
            int penY = GetPenetrationY(playerRect, tileRect);

            // Resolve the *smallest* penetration first
            if (std::abs(penX) < std::abs(penY)) {
                // Horizontal resolution
                playerRect.x -= penX;
                velX = 0.0f;
            }
            else {
                // Vertical resolution
                playerRect.y -= penY;
                velY = 0.0f;

                // If we pushed the player UP, they are on the ground
                if (penY > 0) {
                    onGround = true;
                }
            }
        }
    }
}