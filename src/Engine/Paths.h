#pragma once
#include <string>

/**
 * @brief Resolve a path relative to PROJECT_ROOT.
 */
std::string GetProjectPath(const std::string& path);

/**
 * @brief Convert an absolute path back into a project-relative path.
 *
 * Used by SystemLoader when writing JSON files.
 */
std::string MakeProjectRelative(const std::string& absPath);

/**
 * @brief Join two path segments safely.
 */
std::string JoinPath(const std::string& a, const std::string& b);

/**
 * @brief Extract the filename from a path.
 */
std::string GetFilename(const std::string& path);

/**
 * @brief Extract the directory portion of a path.
 */
std::string GetDirectory(const std::string& path);
