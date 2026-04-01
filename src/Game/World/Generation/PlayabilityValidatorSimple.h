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