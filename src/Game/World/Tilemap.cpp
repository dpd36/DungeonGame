#include "Game/World/Tilemap.h"
#include <stdexcept>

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

