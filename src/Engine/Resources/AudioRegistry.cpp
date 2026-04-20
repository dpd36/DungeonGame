#include "AudioRegistry.h"
#include <fstream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

std::unordered_map<std::string, AudioEntry> AudioRegistry::s_sfx;
std::unordered_map<std::string, AudioEntry> AudioRegistry::s_music;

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
            AudioEntry entry;
            if (value.contains("path") && value["path"].is_string())
            {
                entry.path = value["path"];
            }
            else
            {
                continue;
            }
            if (value.contains("volume") && value["volume"].is_number_integer())
            {
                entry.defaultVolume = value["volume"];
            }
            s_sfx[key] = entry;
        }
    }

    if (j.contains("music") && j["music"].is_object())
    {
        for (auto& [key, value] : j["music"].items())
        {
            AudioEntry entry;
            if (value.contains("path") && value["path"].is_string())
            {
                entry.path = value["path"];
            }
            else
            {
                continue;
            }
            if (value.contains("volume") && value["volume"].is_number_integer())
            {
                entry.defaultVolume = value["volume"];
            }
            s_music[key] = entry;
        }
    }

    return true;
}

std::optional<AudioEntry> AudioRegistry::GetSfx(const std::string& id)
{
}

std::optional<AudioEntry> AudioRegistry::GetMusic(const std::string& id)
{
}

const std::unordered_map<std::string, AudioEntry>& AudioRegistry::GetAllSfx()
{
}

const std::unordered_map<std::string, AudioEntry>& AudioRegistry::GetAllMusic()
{
}