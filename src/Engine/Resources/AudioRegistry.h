#pragma once

#include <string>
#include <optional>
#include <unordered_map>

struct AudioEntry
{
    std::string path;
    int defaultVolume = 100;
};

class AudioRegistry
{
public:
    static bool LoadFromJson(const std::string& fullPath);

    static std::optional<AudioEntry> GetSfx(const std::string& id);
    static std::optional<AudioEntry> GetMusic(const std::string& id);

    static const std::unordered_map<std::string, AudioEntry>& GetAllSfx();
    static const std::unordered_map<std::string, AudioEntry>& GetAllMusic();

private:
    static std::unordered_map<std::string, AudioEntry> s_sfx;
    static std::unordered_map<std::string, AudioEntry> s_music;
};
