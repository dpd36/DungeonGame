#include "Game/System/SystemLoader/LoadAudioResources.h"

#include "Engine/Resources/AudioRegistry.h"
#include "Engine/Audio/AudioManager.h"
#include "Engine/Core/Logging/Log.h"
#include "Engine/Paths.h"

#include <SDL_mixer.h>
#include <string>

namespace Game
{
namespace
{
    Mix_Chunk* LoadSfxFile(const std::string& fullPath)
    {
        return Mix_LoadWAV(fullPath.c_str());
    }

    Mix_Music* LoadMusicFile(const std::string& fullPath)
    {
        return Mix_LoadMUS(fullPath.c_str());
    }
} // anonymous namespace

bool LoadAudioResources(const std::string& registryPath,
                        const std::string& audioFilesBaseDir,
                        AudioManager& audioManager)
{
    Log::Info("LoadAudioResources", "Loading audio registry from: %s", registryPath.c_str());
    Log::Info("LoadAudioResources", "Audio files base directory: %s", audioFilesBaseDir.c_str());

    // 1. Load audio metadata from JSON into AudioRegistry
    if (!AudioRegistry::LoadFromJson(registryPath))
    {
        Log::Error("LoadAudioResources", "Failed to load AudioRegistry.json from %s", registryPath.c_str());
        return false;
    }

    bool allSuccess = true;

    // 2. Load all SFX
    const auto& sfxMap = AudioRegistry::GetAllSfx();
    Log::Info("LoadAudioResources", "Loading %zu SFX files...", sfxMap.size());
    
    for (const auto& [id, entry] : sfxMap)
    {
        const std::string fullPath = JoinPath(audioFilesBaseDir, entry.path);
        Mix_Chunk* sfxHandle = LoadSfxFile(fullPath);
        if (!sfxHandle)
        {
            Log::Error("LoadAudioResources", "Failed to load SFX '%d' from %s: %s", id, fullPath.c_str(), Mix_GetError());
            allSuccess = false;
            continue;
        }

        audioManager.RegisterSFX(id, static_cast<void*>(sfxHandle));
    }

    // 3. Load all Music
    const auto& musicMap = AudioRegistry::GetAllMusic();
    Log::Info("LoadAudioResources", "Loading %zu music files...", musicMap.size());
    
    for (const auto& [id, entry] : musicMap)
    {
        const std::string fullPath = JoinPath(audioFilesBaseDir, entry.path);

        Mix_Music* musicHandle = LoadMusicFile(fullPath);
        if (!musicHandle)
        {
            Log::Error("LoadAudioResources", "Failed to load music '%d' from %s: %s", id, fullPath.c_str(), Mix_GetError());
            allSuccess = false;
            continue;
        }

        audioManager.RegisterMusic(id, static_cast<void*>(musicHandle));
    }

    if (allSuccess)
    {
        Log::Info("LoadAudioResources", "All audio files loaded successfully");
    }
    else
    {
        Log::Warning("LoadAudioResources", "Some audio files failed to load");
    }

    return allSuccess;
}

} // namespace Game
