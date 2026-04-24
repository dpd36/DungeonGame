#pragma once

#include <string>
#include <unordered_map>

/**
 * AudioRegistry
 * -------------
 * Metadata-only registry for audio (SFX + Music).
 * Parses AudioRegistry.json into two maps keyed by integer ID.
 * No SDL, no file I/O beyond JSON parsing.
 */

struct AudioEntry
{
    std::string path;
    int         defaultVolume = 100;
};

class AudioRegistry
{
public:
    // Parse JSON and populate internal maps. Called by LoadAudioResources.
    static bool LoadFromJson(const std::string& fullPath);

    // Bulk access for loader systems (LoadAudioResources).
    static const std::unordered_map<int, AudioEntry>& GetAllSfx();
    static const std::unordered_map<int, AudioEntry>& GetAllMusic();

private:
    static std::unordered_map<int, AudioEntry> s_sfx;
    static std::unordered_map<int, AudioEntry> s_music;
};
