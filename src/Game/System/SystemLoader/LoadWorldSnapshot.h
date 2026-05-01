#pragma once

/**
 * ============================================================================
 * @file LoadWorldSnapshot.h
 * @brief Load-path file I/O helper for world snapshots.
 *
 * OVERVIEW
 * --------
 * Free function that performs all save-file read I/O on behalf of SystemLoader.
 * This is the ONLY function permitted to read runtime save data from disk.
 *
 * RESPONSIBILITIES
 * ----------------
 *   • Open and parse a named .json save file.
 *   • Return the raw JSON root object for downstream deserialization.
 *
 * NON-RESPONSIBILITIES
 * --------------------
 *   • JSON deserialization into game types (performed by GameControlLoop.Load.cpp).
 *   • Path resolution (savesDir is resolved by SystemLoader before calling).
 *   • Entity spawning or world reconstruction.
 *
 * USAGE
 * -----
 * Called exclusively by SystemLoader::LoadWorldSnapshot.
 * Do NOT call this directly from gameplay code.
 *
 * ============================================================================
 */

#include <string>
#include <nlohmann/json.hpp>

namespace Game
{
    using json = nlohmann::json;

    /**
     * @brief Read and parse a world snapshot from disk.
     *
     * @param savesDir Absolute path to the saves directory.
     * @param filename Target filename (basename, e.g. "slot1.json").
     * @param outRoot  Output JSON root; populated on success.
     * @return true on success, false if the file is missing or unparseable.
     */
    bool LoadWorldSnapshot(const std::string& savesDir,
                           const std::string& filename,
                           json& outRoot);

} // namespace Game
