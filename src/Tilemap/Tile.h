/**
 * Tile.h
 * ------
 * Represents a single tile in the Tilemap.
 *
 * This struct is intentionally lightweight and POD-like so that:
 *   - It can be stored efficiently in large Tilemap grids.
 *   - It can be trivially serialized/deserialized by loaders.
 *   - It can be edited easily by the in‑engine tile palette (SCRUM‑96).
 *
 * Context:
 * -----------------
 * Introduces tile‑level collision metadata. This file defines the
 * authoritative schema for all tile collision properties used by:
 *   - The collision system (Collision.cpp)
 *   - The TilemapLoader (TilemapLoader.cpp)
 *   - The editor tile palette (SCRUM‑96)
 *
 * Forward Compatibility:
 * ----------------------
 * Even if the current game does not require hazards, ladders, slopes, etc.,
 * defining these fields now prevents schema churn and avoids future migrations.
 * These fields default to `false` and do not affect existing systems.
 */

#pragma once
#include <unordered_map>
#include <string>

/**
 * TileType
 * - TileType is the high-level category; metadata defines behavior.
 */
enum class TileType {
    Empty = 0,
    Floor,
    Wall,
    ExitDoor,

    // Optional future expansion
    Spike,
    Decoration
};


struct Tile {

    // -------------------------------------------------------------------------
    // Identification
    // -------------------------------------------------------------------------
    // `id` is a generic identifier for the tile type or sprite index.
    // It does NOT imply behavior — behavior is defined by the metadata below.
    int id = 0;

    /**
     * Logical tile category used by generators, debugging, and rendering logic.
     * - It gives each tile a readable base type.
     * - It avoids relying only on arbitrary integer IDs.
     */
    TileType type = TileType::Empty;

    // -------------------------------------------------------------------------
    // Collision & Gameplay Metadata
    // -------------------------------------------------------------------------
    // These booleans define how the tile interacts with the player and physics.
    // Only `isSolid` is currently used by the collision system, but the others
    // are included for forward compatibility with future mechanics.
    //
    // All fields default to `false` so that empty tiles behave as non‑blocking.
    // -------------------------------------------------------------------------

    bool isSolid = false;       // Blocks movement entirely (walls, ground)
    bool isOneWay = false;      // One‑way platforms (collide downward only)
    bool isHazard = false;      // Damages the player (spikes, lava, traps)
    bool isLadder = false;      // Allows vertical climbing
    bool isSlope = false;       // Sloped tile (future physics integration)
    bool isBreakable = false;   // Can be destroyed by player or events


    // -------------------------------------------------------------------------
    // Custom Properties (Editor‑Defined)
    // -------------------------------------------------------------------------
    // Arbitrary key/value pairs for future expansion.
    // Useful for:
    //   - Scripted interactions
    //   - Tile variants
    //   - Editor metadata
    //   - Procedural generation tags
    //
    // Not currently used by the engine, but included for flexibility.
    // -------------------------------------------------------------------------
    std::unordered_map<std::string, std::string> customProperties;

    /**
     * MakeFromType(type)
     * ------------------
     * Factory helper that creates a Tile configured from a logical TileType.
     *
     * Why this helps:
     * - Centralizes how tile metadata is initialized.
     * - Prevents tile setup logic from being duplicated everywhere.
     * - Makes the code easier to extend later without editing many files.
     */
    static Tile MakeFromType(TileType tileType)
    {
        Tile tile;
        tile.SetType(tileType);
        return tile;
    }

    /**
     * SetType(type)
     * -------------
     * Reconfigures this tile's metadata to match the requested TileType.
     *
     * This keeps tile-creation rules in one place, which supports OCP:
     * when a new tile type is added later, this switch is one of the only
     * places that needs to be extended.
     */
    void SetType(TileType tileType)
    {
        // Reset all metadata to safe defaults first.
        type = tileType;
        id = 0;
        isSolid = false;
        isOneWay = false;
        isHazard = false;
        isLadder = false;
        isSlope = false;
        isBreakable = false;
        customProperties.clear();

        switch (tileType) {
            case TileType::Empty:
                id = 0;
                break;

            case TileType::Floor:
                id = 1;
                isSolid = true;     // Following assignment requirement
                break;

            case TileType::Wall:
                id = 2;
                isSolid = true;
                break;

            case TileType::ExitDoor:
                id = 3;
                break;

            case TileType::Spike:
                id = 4;
                isHazard = true;
                break;

            case TileType::Decoration:
                id = 5;
                break;
        }
    }

    /**
     * IsSolidType(type)
     * -----------------
     * Returns whether a logical tile type should be treated as solid.
     *
     * NOTE:
     * The assignment requirement explicitly says Floor and Wall are solid.
     * That is why Floor returns true here.
     */
    static bool IsSolidType(TileType tileType)
    {
        switch (tileType) {
            case TileType::Floor:
            case TileType::Wall:
                return true;

            case TileType::Empty:
            case TileType::ExitDoor:
            case TileType::Spike:
            case TileType::Decoration:
            default:
                return false;
        }
    }

    /**
     * ToDebugChar(type)
     * -----------------
     * Returns a single printable character used to debug the map in console.
     */
    static char ToDebugChar(TileType tileType)
    {
        switch (tileType) {
            case TileType::Empty:      return '.';
            case TileType::Floor:      return 'F';
            case TileType::Wall:       return 'W';
            case TileType::ExitDoor:   return 'E';
            case TileType::Spike:      return 'S';
            case TileType::Decoration: return 'D';
            default:                   return '?';
        }
    }

    /**
     * ToString(type)
     * --------------
     * Returns a readable name for logs and debugging.
     */
    static const char* ToString(TileType tileType)
    {
        switch (tileType) {
            case TileType::Empty:      return "Empty";
            case TileType::Floor:      return "Floor";
            case TileType::Wall:       return "Wall";
            case TileType::ExitDoor:   return "ExitDoor";
            case TileType::Spike:      return "Spike";
            case TileType::Decoration: return "Decoration";
            default:                   return "Unknown";
        }
    }
};

