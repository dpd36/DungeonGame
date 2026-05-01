#pragma once

/**
 * ============================================================================
 * @file SaveWorldSnapshot.h
 * @brief Save-path file I/O helpers for world snapshots.
 *
 * OVERVIEW
 * --------
 * Free functions that perform all save-file I/O on behalf of SystemLoader.
 * These are the ONLY functions permitted to write runtime save data to disk.
 *
 * RESPONSIBILITIES
 * ----------------
 *   • Write a JSON world snapshot to the saves directory.
 *   • List all .json files in the saves directory.
 *   • Delete a named save file from the saves directory.
 *
 * NON-RESPONSIBILITIES
 * --------------------
 *   • JSON construction (performed by GameControlLoop.Save.cpp).
 *   • Path resolution (savesDir is resolved by SystemLoader before calling).
 *   • Entity serialization or ECS access.
 *
 * USAGE
 * -----
 * Called exclusively by SystemLoader::SaveWorldSnapshot,
 * SystemLoader::ListSaveFiles, and SystemLoader::DeleteSaveFile.
 * Do NOT call these directly from gameplay code.
 *
 * ============================================================================
 */

#include <string>
#include <vector>
#include <nlohmann/json.hpp>

namespace Game
{
    using json = nlohmann::json;

    /**
     * @brief Write a world snapshot JSON to disk.
     *
     * @param savesDir Absolute path to the saves directory.
     * @param filename Target filename (with or without .json extension).
     * @param root     Fully-built JSON snapshot to serialize.
     * @return true on success, false on I/O failure.
     */
    bool SaveWorldSnapshot(const std::string& savesDir,
                           const std::string& filename,
                           const json& root);

    /**
     * @brief List all .json save files in the saves directory.
     *
     * @param savesDir Absolute path to the saves directory.
     * @return Sorted list of filenames (basename only, with .json extension).
     */
    std::vector<std::string> ListSaveFiles(const std::string& savesDir);

    /**
     * @brief Delete a named save file from the saves directory.
     *
     * @param savesDir Absolute path to the saves directory.
     * @param filename File to delete (basename, e.g. "slot1.json").
     * @return true if the file was removed, false otherwise.
     */
    bool DeleteSaveFile(const std::string& savesDir, const std::string& filename);

} // namespace Game
