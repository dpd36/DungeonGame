#pragma once

#include <string>
#include <nlohmann/json.hpp>

namespace Game
{
    using json = nlohmann::json;

    /**
     * =========================================================================
     * @brief Load a JSON file from disk.
     *
     * @param path Absolute path to the JSON file.
     *
     * @return Parsed JSON object, or empty json {} on failure.
     *
     * NOTES
     * -----
     * - This function performs file I/O only.
     * - No path reconstruction occurs here.
     * - SystemLoader must resolve project-relative paths before calling this.
     * =========================================================================
     */
    json LoadJsonFile(const std::string& path);

    /**
     * =========================================================================
     * @brief Save a JSON file to disk using an atomic write strategy.
     *
     * @param path Absolute path to the target JSON file.
     * @param data JSON object to serialize.
     *
     * @return true on success, false on failure.
     *
     * NOTES
     * -----
     * - Writes to <path>.tmp first, then renames over the original.
     * - Ensures safe writes even if the process crashes mid-save.
     * =========================================================================
     */
    bool SaveJsonFile(const std::string& path, const json& data);

} // namespace Game
