#pragma once

/**
 * ============================================================================
 * @file FileSystem.h
 * @brief Minimal, platform‑agnostic file utilities for SystemLoader.
 *
 * RESPONSIBILITIES
 * ----------------
 * • List JSON files in a directory
 * • Check file existence
 * • Create directories
 * • Read/write raw text files
 *
 * NON‑RESPONSIBILITIES
 * --------------------
 * • JSON parsing (SystemLoader handles this)
 * • Asset interpretation (registries handle this)
 * • Procedural logic
 *
 * FileSystem is a pure utility layer.
 * ============================================================================
 */

#include <string>
#include <vector>

namespace FileSystem
{
    /**
     * @brief List all *.json files in a directory.
     */
    std::vector<std::string> ListJsonFiles(const std::string& folder);

    /**
     * @brief Check if a file exists.
     */
    bool Exists(const std::string& path);

    /**
     * @brief Ensure a directory exists (creates it if missing).
     */
    bool EnsureDirectory(const std::string& folder);

    /**
     * @brief Read entire file into a string.
     */
    bool ReadTextFile(const std::string& path, std::string& out);

    /**
     * @brief Write entire string to file (overwrites).
     */
    bool WriteTextFile(const std::string& path, const std::string& data);
} // namespace FileSystem
