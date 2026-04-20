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

    if (j.contains("audio") && j["audio"].is_object())
    {
        auto& audio = j["audio"];

        if (audio.contains("sfx") && audio["sfx"].is_object())
        {
            for (auto& [key, value] : audio["sfx"].items())
            {
                AudioEntry entry;
                if (value.is_string())
                {
                    entry.path = value;
                }
                else
                {
                    continue;
                }
                s_sfx[key] = entry;
            }
        }

        if (audio.contains("music") && audio["music"].is_object())
        {
            for (auto& [key, value] : audio["music"].items())
            {
                AudioEntry entry;
                if (value.is_string())
                {
                    entry.path = value;
                }
                else
                {
                    continue;
                }
                s_music[key] = entry;
            }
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