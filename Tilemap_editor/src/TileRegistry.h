#pragma once
#include <vector>
#include "TileDefinition.h"

/*
    TileRegistry
    ------------
    Centralized, static registry of all tile definitions.

    SCRUM‑92 requires:
      - A single source of truth for tile metadata.
      - Shared access between runtime and editor.
      - A minimal API for querying tile definitions.

    Responsibilities:
      - Store all TileDefinition entries.
      - Provide lookup by ID.
      - Provide iteration over all tiles (used by editor UI).

    This registry is intentionally static and simple. Future stories may
    introduce dynamic loading, JSON definitions, or editor-driven updates.
*/
class TileRegistry {
public:
    // Returns a tile definition by ID. Throws if ID is invalid.
    static const TileDefinition& get(int id);

    // Returns a const reference to the full list of tile definitions.
    static const std::vector<TileDefinition>& all();

private:
    // Static storage for all tile definitions.
    static std::vector<TileDefinition> tiles;
};
