#include "Engine/Core/FileSystem.h"

#include <filesystem>
#include <fstream>
#include <sstream>

namespace FileSystem
{
    // -------------------------------------------------------------------------
    // List all *.json files in a directory
    // -------------------------------------------------------------------------
    std::vector<std::string> ListJsonFiles(const std::string& folder)
    {
        std::vector<std::string> result;

        if (!std::filesystem::exists(folder))
            return result;

        for (const auto& entry : std::filesystem::directory_iterator(folder))
        {
            if (!entry.is_regular_file())
                continue;

            const auto& path = entry.path();
            if (path.extension() == ".json")
                result.push_back(path.string());
        }

        return result;
    }

    // -------------------------------------------------------------------------
    // Check if a file exists
    // -------------------------------------------------------------------------
    bool Exists(const std::string& path)
    {
        return std::filesystem::exists(path);
    }

    // -------------------------------------------------------------------------
    // Ensure directory exists
    // -------------------------------------------------------------------------
    bool EnsureDirectory(const std::string& folder)
    {
        if (std::filesystem::exists(folder))
            return true;

        try
        {
            return std::filesystem::create_directories(folder);
        }
        catch (...)
        {
            return false;
        }
    }

    // -------------------------------------------------------------------------
    // Read entire file into a string
    // -------------------------------------------------------------------------
    bool ReadTextFile(const std::string& path, std::string& out)
    {
        std::ifstream file(path);
        if (!file.is_open())
            return false;

        std::ostringstream ss;
        ss << file.rdbuf();
        out = ss.str();
        return true;
    }

    // -------------------------------------------------------------------------
    // Write entire string to file (overwrite)
    // -------------------------------------------------------------------------
    bool WriteTextFile(const std::string& path, const std::string& data)
    {
        std::ofstream file(path);
        if (!file.is_open())
            return false;

        file << data;
        return true;
    }
} // namespace FileSystem
