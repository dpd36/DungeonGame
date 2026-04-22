#include "Game/System/SystemLoader/LoadAudioResources.h"

#include "Engine/Resources/AudioRegistry.h"
#include "Engine/Audio/AudioManager.h"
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
    // 1. Load audio metadata from JSON into AudioRegistry
    if (!AudioRegistry::LoadFromJson(registryPath))
    {
        // Optional: log failure here
        return false;
    }

    bool allSuccess = true;

    // 2. Load all SFX
    const auto& sfxMap = AudioRegistry::GetAllSfx();
    for (const auto& [id, entry] : sfxMap)
    {
        const std::string fullPath = JoinPath(audioFilesBaseDir, entry.path);
        Mix_Chunk* sfxHandle = LoadSfxFile(fullPath);
        if (!sfxHandle)
        {
            // Optional: log Mix_GetError() here
            allSuccess = false;
            continue;
        }

        audioManager.RegisterSFX(id, static_cast<void*>(sfxHandle));
    }

    // 3. Load all Music
    const auto& musicMap = AudioRegistry::GetAllMusic();
    for (const auto& [id, entry] : musicMap)
    {
        const std::string fullPath = JoinPath(audioFilesBaseDir, entry.path);

        Mix_Music* musicHandle = LoadMusicFile(fullPath);
        if (!musicHandle)
        {
            // Optional: log Mix_GetError() here
            allSuccess = false;
            continue;
        }

        audioManager.RegisterMusic(id, static_cast<void*>(musicHandle));
    }

    return allSuccess;
}

} // namespace Game
