#pragma once
#include <SDL2/SDL.h>

/*
    AABBIntersect
    -------------
    Returns true if two axis-aligned bounding boxes overlap.
    This is the basic "do these rectangles collide?" test.
*/
bool AABBIntersect(const SDL_Rect& a, const SDL_Rect& b);

/*
    GetPenetrationX
    ----------------
    Computes how far rectangle A has penetrated into rectangle B
    along the X axis.

    Positive return value  → A should be pushed LEFT
    Negative return value  → A should be pushed RIGHT

    We return the *smallest magnitude* penetration so the correction
    moves the player the minimum distance needed to resolve the collision.
*/
int GetPenetrationX(const SDL_Rect& a, const SDL_Rect& b);

/*
    GetPenetrationY
    ----------------
    Computes how far rectangle A has penetrated into rectangle B
    along the Y axis.

    Positive return value  → A should be pushed UP
    Negative return value  → A should be pushed DOWN

    Same idea as X penetration: choose the smallest correction needed.
*/
int GetPenetrationY(const SDL_Rect& a, const SDL_Rect& b);
