#include "TileRegistry.h"
#include <stdexcept>

/*
    Static tile list
    ----------------
    This is the minimal set of tiles required to unblock SCRUM‑92.

    Notes:
      - spriteIndex values correspond to positions in the tileset atlas.
      - collision values use your existing CollisionType enum.
      - isAnimated is included for future expansion.

    These definitions will later be replaced or expanded by:
      - editor-driven tile creation
      - external metadata files
      - tileset import pipeline
*/
std::vector<TileDefinition> TileRegistry::tiles = {
    { 0, "Empty", 0, CollisionType::None, false },
    { 1, "Wall",  1, CollisionType::Solid, false },
    { 2, "Water", 2, CollisionType::Liquid, true },
};
/*
    get(int id)
    -----------
    Returns a tile definition by ID.

    Throws std::runtime_error if the ID is not found.
    This is intentional: invalid tile IDs indicate a logic error in the
    editor or runtime pipeline and should not fail silently.
*/
const TileDefinition& TileRegistry::get(int id) {
    for (const auto& t : tiles) {
        if (t.id == id) return t;
    }
    throw std::runtime_error("TileRegistry::get - invalid tile id");
}

/*
    all()
    -----
    Returns a const reference to the full tile list.

    Used by:
      - Tilemap Editor (palette, properties panel, viewport)
      - Runtime (chunk builder, collision system)
*/
const std::vector<TileDefinition>& TileRegistry::all() {
    return tiles;
}
