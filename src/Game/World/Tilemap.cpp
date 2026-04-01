#include "Game/World/Tilemap.h"


// ============================================================================
// Constructor
// ----------------------------------------------------------------------------
// PURPOSE:
//   Allocate a tilemap with explicit dimensions and tile size. All tiles are
//   default‑initialized using the Tile struct defaults.
//
// NOTES:
//   • width/height are in tile units.
//   • tileWidth/tileHeight are in pixels.
//   • tiles are full Tile objects (not IDs).
// ============================================================================
Tilemap::Tilemap(int width, int height, int tileWidth, int tileHeight)
    : width(width),
      height(height),
      tileWidth(tileWidth),
      tileHeight(tileHeight)
{
    tiles.resize(width * height);  // Each Tile default‑constructs cleanly
}

// ============================================================================
// GetTile (non‑const)
// ----------------------------------------------------------------------------
// PURPOSE:
//   Fast, unchecked access to a Tile object.
//
// NOTES:
//   • Caller must ensure IsInBounds(x, y) is true.
//   • Returns a reference to the actual Tile stored in the map.
// ============================================================================
Tile& Tilemap::GetTile(int x, int y)
{
    return tiles[y * width + x];
}

// ============================================================================
// GetTile (const)
// ----------------------------------------------------------------------------
// PURPOSE:
//   Read‑only access to a Tile object.
//
// NOTES:
//   • Same indexing rules as non‑const version.
// ============================================================================
const Tile& Tilemap::GetTile(int x, int y) const
{
    return tiles[y * width + x];
}

// ============================================================================
// GetTileType
// ----------------------------------------------------------------------------
// PURPOSE:
//   Return a tile's logical type safely.
//
// NOTES:
//   • Returns TileType::Empty for out-of-bounds access.
//   • Keeps lookup logic safe for systems that only need tile type.
// ============================================================================
TileType Tilemap::GetTileType(int x, int y) const
{
    if (!IsInBounds(x, y))
    {
        return TileType::Empty;  // Safe fallback prevents invalid memory access during tile queries.
    }

    return tiles[y * width + x].type;  // Returns only the tile type, which keeps this helper lightweight and data-focused.
}

// ============================================================================
// SetTile
// ----------------------------------------------------------------------------
// PURPOSE:
//   Update a tile's logical type safely.
//
// NOTES:
//   • Ignores out-of-bounds writes.
//   • Also keeps isSolid synchronized with the chosen tile type.
// ============================================================================
void Tilemap::SetTile(int x, int y, TileType type)
{
    if (!IsInBounds(x, y))
    {
        return;  // Ignores invalid writes safely, which avoids accidental memory corruption.
    }

    Tile& tile = tiles[y * width + x];  // Gets the stored tile once, which keeps the update simple and efficient.
    tile.type = type;                   // Updates the tile's logical type, which is the main requirement for tile placement.

    switch (type)
    {
        case TileType::Floor:
        case TileType::Wall:
        case TileType::Platform:
            tile.isSolid = true;   // Marks terrain-like tiles as solid, which keeps collision metadata aligned with tile type.
            break;

        case TileType::Empty:
        case TileType::Entrance:
        case TileType::Exit:
        default:
            tile.isSolid = false;  // Keeps non-blocking tiles non-solid, which prevents unintended collision behavior.
            break;
    }
}

// ============================================================================
// GetTileRect
// ----------------------------------------------------------------------------
// PURPOSE:
//   Convert tile coordinates into world-space pixel coordinates.
//
// NOTES:
//   • Returns an engine-level TileRect, not SDL_Rect.
//   • This keeps Tilemap independent from the rendering layer.
// ============================================================================
TileRect Tilemap::GetTileRect(int x, int y) const
{
    TileRect rect;
    rect.x = x * tileWidth;   // Converts tile X into world X using the map's configured tile width.
    rect.y = y * tileHeight;  // Converts tile Y into world Y using the map's configured tile height.
    rect.w = tileWidth;       // Uses the configured tile width, which avoids hard-coded pixel sizes.
    rect.h = tileHeight;      // Uses the configured tile height, which avoids hard-coded pixel sizes.
    return rect;
}

// ============================================================================
// IsSolid
// ----------------------------------------------------------------------------
// PURPOSE:
//   Identify whether a tile type should block movement.
//
// NOTES:
//   • Centralizes solid rules in one place so other systems stay consistent.
// ============================================================================
bool Tilemap::IsSolid(TileType type) const
{
    switch (type)
    {
        case TileType::Floor:
        case TileType::Wall:
        case TileType::Platform:
            return true;   // Treats terrain tiles as solid, which supports stable collision logic.

        case TileType::Empty:
        case TileType::Entrance:
        case TileType::Exit:
        default:
            return false;  // Treats non-blocking gameplay markers as non-solid, which avoids incorrect collisions.
    }
}
// ============================================================================
// IsInBounds
// ----------------------------------------------------------------------------
// PURPOSE:
//   Validate whether (x, y) lies inside the tilemap grid.
//
// RETURNS:
//   true  - coordinates are valid
//   false - outside tilemap bounds
// ============================================================================
bool Tilemap::IsInBounds(int x, int y) const
{
    return x >= 0 && x < width &&
           y >= 0 && y < height;
}

