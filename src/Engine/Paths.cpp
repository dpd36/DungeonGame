/**
 * ============================================================================
 * @file Paths.cpp
 * @brief Utility helpers for normalizing and manipulating engine file paths.
 *
 * OVERVIEW
 * --------
 * These functions provide a consistent way to resolve, join, and inspect paths
 * across the engine. They DO NOT perform any file I/O. Their only job is to
 * normalize path strings so that higher-level systems (e.g., SystemLoader)
 * can safely open files without worrying about working directories or OS
 * differences.
 *
 * DESIGN NOTES
 * ------------
 * - GetProjectPath() resolves relative paths against PROJECT_ROOT.
 * - MakeProjectRelative() converts absolute paths back into project-relative
 *   form for writing JSON files.
 * - JoinPath() safely concatenates two path segments.
 * - GetFilename() and GetDirectory() wrap std::filesystem.
 *
 * SystemLoader remains the ONLY subsystem allowed to perform actual file I/O.
 *
 * ============================================================================
 */

#include "Engine/Paths.h"
#include <filesystem>

namespace fs = std::filesystem;

/**
 * @brief Resolve a path relative to the project root.
 */
std::string GetProjectPath(const std::string& path)
{
    fs::path p(path);

    if (p.is_absolute())
        return p.generic_string();

    return (fs::path(PROJECT_ROOT) / p).generic_string();
}

/**
 * @brief Convert an absolute path back into a project-relative path.
 *
 * If the path is already relative, it is returned unchanged.
 * If the path is outside PROJECT_ROOT, it is returned unchanged (safety).
 *
 * Example:
 *   PROJECT_ROOT = "/GameProject/"
 *   abs = "/GameProject/Data/Entities/Slime.json"
 *   -> "Data/Entities/Slime.json"
 */
std::string MakeProjectRelative(const std::string& absPath)
{
    fs::path abs(absPath);
    fs::path root(PROJECT_ROOT);

    // Normalize both
    abs = fs::weakly_canonical(abs);
    root = fs::weakly_canonical(root);

    // If absPath is not inside PROJECT_ROOT, return unchanged
    if (abs.string().find(root.string()) != 0)
        return abs.generic_string();

    // Strip PROJECT_ROOT prefix
    fs::path rel = fs::relative(abs, root);
    return rel.generic_string();
}

/**
 * @brief Join two path segments safely.
 */
std::string JoinPath(const std::string& a, const std::string& b)
{
    if (a.empty()) return b;
    if (b.empty()) return a;

    bool aSlash = (a.back() == '/' || a.back() == '\\');
    bool bSlash = (b.front() == '/' || b.front() == '\\');

    std::string result;

    if (aSlash && bSlash)
        result = a + b.substr(1);
    else if (!aSlash && !bSlash)
        result = a + "/" + b;
    else
        result = a + b;

    // Determine if the result ends with a file (contains a dot after last slash)
    size_t lastSlash = result.find_last_of("/\\");
    size_t lastDot   = result.find_last_of('.');

    bool looksLikeFile = (lastDot != std::string::npos && lastDot > lastSlash);

    // Append slash only for directories
    if (!looksLikeFile && result.back() != '/')
        result.push_back('/');

    return result;
}

/**
 * @brief Extract the filename from a path.
 */
std::string GetFilename(const std::string& path)
{
    return fs::path(path).filename().string();
}

/**
 * @brief Extract the directory portion of a path.
 */
std::string GetDirectory(const std::string& path)
{
    return fs::path(path).parent_path().generic_string();
}
