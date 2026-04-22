#include "AudioRegistry.h"

#include <fstream>
#include <nlohmann/json.hpp>
#include <algorithm>

using json = nlohmann::json;

std::unordered_map<int, AudioEntry> AudioRegistry::s_sfx;
std::unordered_map<int, AudioEntry> AudioRegistry::s_music;

namespace
{
    bool IsValidPath(const std::string& path)
    {
        if (path.empty()) return false;
        if (path[0] == '/') return false;
        if (path.find("..") != std::string::npos) return false;
        return true;
    }

    int ClampVolume(int v)
    {
        return std::clamp(v, 0, 128);
    }
}

bool AudioRegistry::LoadFromJson(const std::string& fullPath)
{
    std::ifstream file(fullPath);
    if (!file.is_open())
        return false;

    json j;
    try
    {
        file >> j;
    }
    catch (const json::parse_error&)
    {
        return false;
    }

    s_sfx.clear();
    s_music.clear();

    if (j.contains("sfx") && j["sfx"].is_array())
    {
        for (const auto& item : j["sfx"])
        {
            if (!item.is_object()) continue;
            if (!item.contains("id")   || !item["id"].is_number_integer()) continue;
            if (!item.contains("path") || !item["path"].is_string())       continue;

            const int id = item["id"].get<int>();
            AudioEntry entry;
            entry.path = item["path"].get<std::string>();

            if (!IsValidPath(entry.path))
                continue;

            int vol = 100;
            if (item.contains("volume") && item["volume"].is_number_integer())
                vol = item["volume"].get<int>();
            entry.defaultVolume = ClampVolume(vol);

            s_sfx[id] = entry;
        }
    }

    if (j.contains("music") && j["music"].is_array())
    {
        for (const auto& item : j["music"])
        {
            if (!item.is_object()) continue;
            if (!item.contains("id")   || !item["id"].is_number_integer()) continue;
            if (!item.contains("path") || !item["path"].is_string())       continue;

            const int id = item["id"].get<int>();
            AudioEntry entry;
            entry.path = item["path"].get<std::string>();

            if (!IsValidPath(entry.path))
                continue;

            int vol = 100;
            if (item.contains("volume") && item["volume"].is_number_integer())
                vol = item["volume"].get<int>();
            entry.defaultVolume = ClampVolume(vol);

            s_music[id] = entry;
        }
    }

    return true;
}

const std::unordered_map<int, AudioEntry>& AudioRegistry::GetAllSfx()
{
    return s_sfx;
}

const std::unordered_map<int, AudioEntry>& AudioRegistry::GetAllMusic()
{
    return s_music;
}
