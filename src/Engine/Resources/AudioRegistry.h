#pragma once

#include <string>
#include <optional>
#include <unordered_map>


/* OVERVIEW
* ===================================================================================
AudioRegistry is a metadata-only registry that parses Data/AudioRegistry.json   
at engine startup into two in-memory lookup maps — one for sound effects and 
one for music tracks. Each entry is represented by an AudioEntry struct 
containing a file path and a defaultVolume defaulting to 100. Static methods 
expose lookup access by string ID for individual entries or the full maps, 
while the registry itself remains entirely decoupled from SDL, playback, 
and runtime file-loading logic, keeping all audio metadata centralized in one place.
* ===================================================================================
*/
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
