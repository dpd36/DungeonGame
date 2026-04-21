#include "ResourceLoader.h"
#include "AudioRegistry.h"
#include "AudioManager.h"

#include <SDL_mixer.h>

namespace Game
{

bool ResourceLoader::LoadAllAudio(AudioManager& audioManager, const std::string& dataRoot)
{
    bool allSuccess = true;

    // Load all SFX
    const auto& sfxMap = AudioRegistry::GetAllSfx();
    for (const auto& [id, entry] : sfxMap)
    {
        // Construct full path: dataRoot + entry.path (e.g., "/path/to/data/../Sfx/explosion.wav")
        std::string fullPath = dataRoot + "/../" + entry.path;
        
        Mix_Chunk* sfxHandle = Mix_LoadWAV(fullPath.c_str());
        if (!sfxHandle)
        {
            // Log error but continue loading other files
            allSuccess = false;
            continue;
        }

        audioManager.RegisterSFX(id, static_cast<void*>(sfxHandle));
    }

    // Load all Music
    const auto& musicMap = AudioRegistry::GetAllMusic();
    for (const auto& [id, entry] : musicMap)
    {
        // Construct full path: dataRoot + entry.path (e.g., "/path/to/data/../Music/boss_theme.ogg")
        std::string fullPath = dataRoot + "/../" + entry.path;
        
        Mix_Music* musicHandle = Mix_LoadMUS(fullPath.c_str());
        if (!musicHandle)
        {
            // Log error but continue loading other files
            allSuccess = false;
            continue;
        }

        audioManager.RegisterMusic(id, static_cast<void*>(musicHandle));
    }

    return allSuccess;
}

} // namespace Game
