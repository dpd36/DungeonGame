#include "Tests/TestChunkLoading.h"
#include "Game/World/Tilemap.h"

#include <iostream>

// Converts TileType values into simple printable characters for this isolated test only.
// Keeping this here avoids putting debug/presentation logic into Tile or Tilemap.
static char TileTypeToChar(TileType type)
{
    switch (type)
    {
        case TileType::Empty:    return '.';
        case TileType::Floor:    return 'F';
        case TileType::Wall:     return 'W';
        case TileType::Platform: return 'P';
        case TileType::Entrance: return 'N';
        case TileType::Exit:     return 'E';
        // case TileType::ExitDoor: return 'E';
        default:                 return '?';
    }
}

// Small isolated validation for Task 1.
// This stays in the test layer so Tile, Tilemap, and TilemapLoader remain pure engine/data code.
void TestChunkLoading()
{
    std::cout << "=== Tilemap Data Structure Test ===\n";

    Tilemap map(10, 6, 32, 32);  // Creates a small hardcoded map for validation, which satisfies the task requirement without touching loader logic.

    // Build a simple floor row.
    for (int x = 0; x < map.GetWidth(); ++x)
    {
        map.SetTile(x, 5, TileType::Floor);  // Verifies row-major writes and basic tile placement using the new setter.
    }

    // Add sample tiles for validation.
    map.SetTile(0, 0, TileType::Wall);       // Verifies wall placement in the top-left corner.
    map.SetTile(1, 0, TileType::Wall);       // Verifies adjacent wall placement.
    map.SetTile(2, 4, TileType::Platform);   // Verifies optional platform support.
    map.SetTile(0, 4, TileType::Entrance);   // Verifies a non-solid gameplay marker tile.
    map.SetTile(8, 4, TileType::ExitDoor);   // Verifies the task-required exit-door support.

    // Print the test map.
    for (int y = 0; y < map.GetHeight(); ++y)
    {
        for (int x = 0; x < map.GetWidth(); ++x)
        {
            std::cout << TileTypeToChar(map.GetTileType(x, y)) << ' ';  // Reads tile types safely without exposing rendering/debug logic in Tilemap.
        }
        std::cout << '\n';
    }

    // Validate safe out-of-bounds behavior.
    TileType outOfBounds = map.GetTileType(-1, 0);  // Intentionally queries outside the map to verify safe fallback behavior.
    std::cout << "\nOut-of-bounds lookup returned Empty: "
              << (outOfBounds == TileType::Empty ? "PASS" : "FAIL") << '\n';

    // Validate rectangle conversion.
    TileRect exitRect = map.GetTileRect(8, 4);  // Uses the engine-level rectangle type so Tilemap stays SDL-free.
    std::cout << "Exit rect = { x: " << exitRect.x
              << ", y: " << exitRect.y
              << ", w: " << exitRect.w
              << ", h: " << exitRect.h << " }\n";

    // Validate solid logic.
    std::cout << "Floor solid check: "
              << (map.IsSolid(TileType::Floor) ? "PASS" : "FAIL") << '\n';

    std::cout << "Wall solid check: "
              << (map.IsSolid(TileType::Wall) ? "PASS" : "FAIL") << '\n';

    std::cout << "Empty non-solid check: "
              << (!map.IsSolid(TileType::Empty) ? "PASS" : "FAIL") << '\n';

    std::cout << "ExitDoor non-solid check: "
              << (!map.IsSolid(TileType::ExitDoor) ? "PASS" : "FAIL") << '\n';

    std::cout << "\nTilemap data structure test completed.\n";
}