#include "AudioRegistry.h"
#include <fstream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

std::unordered_map<std::string, AudioEntry> AudioRegistry::s_sfx;
std::unordered_map<std::string, AudioEntry> AudioRegistry::s_music;


// Parses "sfx" and "music" blocks from the given JSON file, populating s_sfx and s_music.
// Clears both maps before loading. Entries missing a valid "path" field are skipped.
bool AudioRegistry::LoadFromJson(const std::string& fullPath)
{
    std::ifstream file(fullPath);
    if (!file.is_open())
    {
        return false;
    }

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

    if (j.contains("sfx") && j["sfx"].is_object())
    {
        for (auto& [key, value] : j["sfx"].items())
        {
            if (!value.is_object() || !value.contains("path"))
                continue;
            AudioEntry entry;
            entry.path = value["path"].get<std::string>();
            entry.defaultVolume = value.value("volume", 100);
            s_sfx[key] = entry;
        }
    }

    if (j.contains("music") && j["music"].is_object())
    {
        for (auto& [key, value] : j["music"].items())
        {
            if (!value.is_object() || !value.contains("path"))
                continue;
            AudioEntry entry;
            entry.path = value["path"].get<std::string>();
            entry.defaultVolume = value.value("volume", 100);
            s_music[key] = entry;
        }
    }

    return true;
}

std::optional<AudioEntry> AudioRegistry::GetSfx(const std::string& id)
{
    auto it = s_sfx.find(id);
    if (it != s_sfx.end())
    {
        return it->second;
    }
    return std::nullopt;
}

std::optional<AudioEntry> AudioRegistry::GetMusic(const std::string& id)
{
    auto it = s_music.find(id);
    if (it != s_music.end())
    {
        return it->second;
    }
    return std::nullopt;
}

const std::unordered_map<std::string, AudioEntry>& AudioRegistry::GetAllSfx()
{
    return s_sfx;
}

const std::unordered_map<std::string, AudioEntry>& AudioRegistry::GetAllMusic()
{
    return s_music;
}