#pragma once

// Simple engine-level rectangle type used by Tilemap.
// This keeps Tilemap independent from SDL and the rendering layer.
struct TileRect
{
    int x = 0;  // World-space X position in pixels, which helps rendering and collision convert tile coordinates consistently.
    int y = 0;  // World-space Y position in pixels, which helps rendering and collision convert tile coordinates consistently.
    int w = 0;  // Rectangle width in pixels, which matches the tile width stored by the map.
    int h = 0;  // Rectangle height in pixels, which matches the tile height stored by the map.
};