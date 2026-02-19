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
