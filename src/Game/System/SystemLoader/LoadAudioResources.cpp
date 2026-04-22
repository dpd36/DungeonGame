#include "Game/System/SystemLoader/LoadAudioResources.h"
#include "Engine/Resources/AudioRegistry.h"
#include "Engine/Audio/AudioManager.h"

#include <SDL_mixer.h>

namespace Game
{

bool LoadAudioResources(const std::string& registryPath,
                       const std::string& audioFilesBaseDir,
                       AudioManager& audioManager)
{
    // Load audio metadata from JSON
    if (!AudioRegistry::LoadFromJson(registryPath))
    {
        return false;
    }

    bool allSuccess = true;

    // Load all SFX
    const auto& sfxMap = AudioRegistry::GetAllSfx();
    for (const auto& [id, entry] : sfxMap)
    {
        std::string fullPath = audioFilesBaseDir + "/" + entry.path;
        
        Mix_Chunk* sfxHandle = Mix_LoadWAV(fullPath.c_str());
        if (!sfxHandle)
        {
            allSuccess = false;
            continue;
        }

        audioManager.RegisterSFX(id, static_cast<void*>(sfxHandle));
    }

    // Load all Music
    const auto& musicMap = AudioRegistry::GetAllMusic();
    for (const auto& [id, entry] : musicMap)
    {
        std::string fullPath = audioFilesBaseDir + "/" + entry.path;
        
        Mix_Music* musicHandle = Mix_LoadMUS(fullPath.c_str());
        if (!musicHandle)
        {
            allSuccess = false;
            continue;
        }

        audioManager.RegisterMusic(id, static_cast<void*>(musicHandle));
    }

    return allSuccess;
}

} // namespace Game
