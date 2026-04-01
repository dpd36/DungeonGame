#pragma once
#include "Game/World/Tilemap.h"
#include "Game/World/TileType.h"
#include <vector>
#include <cmath>

/*
 * PlayabilityValidatorSimple (UPGRADED)
 * -------------------------------------
 * Now checks:
 * ✔ unreachable platforms
 * ✔ impossible jumps
 * ✔ unsafe hazards
 * ✔ gaps too large
 *
 * Still:
 * ✔ SRP compliant
 * ✔ low dependency
 * ✔ safe + conservative
 */

class PlayabilityValidatorSimple
{
public:

    bool ValidateBasicTraversal(const Tilemap& map) const
    {
        const int width = map.GetWidth();
        const int height = map.GetHeight();

        for (int y = 0; y < height; ++y)
        {
            for (int x = 0; x < width; ++x)
            {
                if (!map.IsInBounds(x, y)) continue;

                const Tile& tile = map.GetTile(x, y);

                if (IsStandable(map, x, y))
                {
                    if (IsStandingOnHazard(map, x, y))
                        return false;
                    // Prevents unavoidable damage zones

                    if (IsOverTooWideGap(map, x, y))
                        return false;
                    // Prevents pits wider than jump range

                    if (!HasReachableNeighbor(map, x, y))
                        return false;
                    // Prevents dead platforms
                }
            }
        }

        return true;
    }

private:

    static constexpr int MAX_JUMP_UP = 3;
    static constexpr int MAX_JUMP_ACROSS = 4;
    static constexpr int MAX_SAFE_DROP = 5;

    bool IsStandable(const Tilemap& map, int x, int y) const
    {
        if (!map.IsInBounds(x, y)) return false;

        const Tile& current = map.GetTile(x, y);

        if (current.type != TileType::Empty)
            return false;

        if (!map.IsInBounds(x, y + 1))
            return false;

        const Tile& below = map.GetTile(x, y + 1);

        return below.isSolid;
    }

    bool IsStandingOnHazard(const Tilemap& map, int x, int y) const
    {
        if (!map.IsInBounds(x, y + 1)) return false;

        const Tile& below = map.GetTile(x, y + 1);

        return below.isHazard;
        // If ground itself is hazard → unavoidable damage
    }

    bool IsOverTooWideGap(const Tilemap& map, int x, int y) const
    {
        int gapWidth = 0;

        for (int dx = 1; dx <= MAX_JUMP_ACROSS + 2; ++dx)
        {
            int nx = x + dx;

            if (!map.IsInBounds(nx, y + 1))
                break;

            const Tile& below = map.GetTile(nx, y + 1);

            if (!below.isSolid)
            {
                gapWidth++;
            }
            else
            {
                break;
            }
        }

        return gapWidth > MAX_JUMP_ACROSS;
        // Rejects gaps larger than jump capability
    }

    bool HasReachableNeighbor(const Tilemap& map, int x, int y) const
    {
        for (int dx = -MAX_JUMP_ACROSS; dx <= MAX_JUMP_ACROSS; ++dx)
        {
            for (int dy = -MAX_JUMP_UP; dy <= MAX_SAFE_DROP; ++dy)
            {
                int nx = x + dx;
                int ny = y + dy;

                if (!map.IsInBounds(nx, ny)) continue;
                if (nx == x && ny == y) continue;

                if (!IsStandable(map, nx, ny)) continue;

                if (std::abs(dx) > MAX_JUMP_ACROSS) continue;
                if (dy < -MAX_JUMP_UP) continue;
                if (dy > MAX_SAFE_DROP) continue;

                return true;
            }
        }

        return false;
    }
};