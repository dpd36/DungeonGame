#pragma once

#include <cmath>

/**
 * @file Direction.h
 * @brief Enumerates cardinal + diagonal directions used for movement,
 *        animation, and combat, with helper utilities for conversion.
 *
 * CHANGE LOG (SCRUM‑164):
 *  - Added diagonal directions (NE, NW, SE, SW) for future animation expansion.
 *  - Added FromAngle() for converting radians/degrees → direction.
 *  - Added FlipHorizontal() for sprite mirroring.
 *  - Added Opposite() for AI, knockback, and combat logic.
 *  - Added ToAnimationSuffix() for animation key generation.
 *  - Added ToString() for debug overlays.
 *
 * Notes:
 *   - Current game uses only 4-direction animations.
 *   - Diagonal support is included for future expansion without refactoring.
 */

namespace Game
{
    namespace Direction
    {
        enum Type
        {
            None = 0,

            North,
            South,
            East,
            West,

            NorthEast,
            NorthWest,
            SouthEast,
            SouthWest
        };

        inline Type FromVector(float x, float y)
        {
            if (x == 0.0f && y == 0.0f)
                return None;

            const bool up    = (y < 0.0f);
            const bool down  = (y > 0.0f);
            const bool right = (x > 0.0f);
            const bool left  = (x < 0.0f);

            // Diagonals
            if (up && right)  return NorthEast;
            if (up && left)   return NorthWest;
            if (down && right) return SouthEast;
            if (down && left)  return SouthWest;

            // Cardinals
            if (up)    return North;
            if (down)  return South;
            if (right) return East;
            if (left)  return West;

            return None;
        }

        inline Type FromAngle(float angle)
        {
            // Convert degrees → radians if needed
            if (std::abs(angle) > 6.283185f)
                angle *= 0.017453292f;

            // Normalize
            while (angle >  3.14159265f) angle -= 6.2831853f;
            while (angle < -3.14159265f) angle += 6.2831853f;

            return FromVector(std::cos(angle), std::sin(angle));
        }

        inline const char* ToString(Type dir)
        {
            switch (dir)
            {
                case North:     return "North";
                case South:     return "South";
                case East:      return "East";
                case West:      return "West";
                case NorthEast: return "NorthEast";
                case NorthWest: return "NorthWest";
                case SouthEast: return "SouthEast";
                case SouthWest: return "SouthWest";
                default:        return "None";
            }
        }

        inline const char* ToAnimationSuffix(Type dir)
        {
            switch (dir)
            {
                case North:     return "north";
                case South:     return "south";
                case East:      return "east";
                case West:      return "west";
                case NorthEast: return "ne";
                case NorthWest: return "nw";
                case SouthEast: return "se";
                case SouthWest: return "sw";
                default:        return "none";
            }
        }

        inline Type FlipHorizontal(Type dir)
        {
            switch (dir)
            {
                case East:      return West;
                case West:      return East;
                case NorthEast: return NorthWest;
                case NorthWest: return NorthEast;
                case SouthEast: return SouthWest;
                case SouthWest: return SouthEast;
                default:        return dir;
            }
        }

        inline Type Opposite(Type dir)
        {
            switch (dir)
            {
                case North:     return South;
                case South:     return North;
                case East:      return West;
                case West:      return East;
                case NorthEast: return SouthWest;
                case NorthWest: return SouthEast;
                case SouthEast: return NorthWest;
                case SouthWest: return NorthEast;
                default:        return None;
            }
        }

        inline void ToVector(Type dir, float& outX, float& outY)
        {
            switch (dir)
            {
                case North:     outX =  0.0f; outY = -1.0f; break;
                case South:     outX =  0.0f; outY =  1.0f; break;
                case East:      outX =  1.0f; outY =  0.0f; break;
                case West:      outX = -1.0f; outY =  0.0f; break;

                case NorthEast: outX =  0.7071067f; outY = -0.7071067f; break;
                case NorthWest: outX = -0.7071067f; outY = -0.7071067f; break;
                case SouthEast: outX =  0.7071067f; outY =  0.7071067f; break;
                case SouthWest: outX = -0.7071067f; outY =  0.7071067f; break;

                default:        outX =  0.0f; outY =  0.0f; break;
            }
        }

    }
} // namespace Game