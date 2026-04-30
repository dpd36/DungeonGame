/**
 * ============================================================================
 * @file SaveWorldSnapshot.cpp
 * @brief Save-path file I/O implementation for world snapshots.
 *
 * ARCHITECTURAL INVARIANTS
 * ------------------------
 * - All paths must be absolute before calling these functions.
 * - savesDir is resolved by SystemLoader via GetProjectPath().
 * - JSON construction is NOT performed here; callers build the json object.
 * - SaveJsonFile() writes atomically via a .tmp rename strategy.
 *
 * ============================================================================
 */

#include "Game/System/SystemLoader/SaveWorldSnapshot.h"
#include "Game/System/SystemLoader/LoaderHelpers.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Logging/Log.h"

#include <algorithm>
#include <filesystem>

namespace Game
{
    bool SaveWorldSnapshot(const std::string& savesDir,
                           const std::string& filename,
                           const json& root)
    {
        if (!FileSystem::EnsureDirectory(savesDir))
        {
            Log::Error("SaveWorldSnapshot",
                       "Failed to create saves directory: '%s'",
                       savesDir.c_str());
            return false;
        }

        // Normalize extension
        std::string name = filename;
        if (name.size() < 5 || name.compare(name.size() - 5, 5, ".json") != 0)
            name += ".json";

        const std::string outPath = savesDir + "/" + name;
        return SaveJsonFile(outPath, root);
    }

    std::vector<std::string> ListSaveFiles(const std::string& savesDir)
    {
        std::vector<std::string> files;

        if (!FileSystem::Exists(savesDir))
            return files;

        // ListJsonFiles returns absolute paths; extract basename only.
        const auto paths = FileSystem::ListJsonFiles(savesDir);
        files.reserve(paths.size());

        for (const auto& p : paths)
        {
            const auto sep = p.find_last_of("/\\");
            files.push_back(sep != std::string::npos ? p.substr(sep + 1) : p);
        }

        std::sort(files.begin(), files.end());
        return files;
    }

    bool DeleteSaveFile(const std::string& savesDir, const std::string& filename)
    {
        const std::string path = savesDir + "/" + filename;

        std::error_code ec;
        const bool removed = std::filesystem::remove(path, ec);

        if (ec)
        {
            Log::Error("SaveWorldSnapshot",
                       "Failed to delete save '%s': %s",
                       path.c_str(),
                       ec.message().c_str());
            return false;
        }

        return removed;
    }

} // namespace Game
