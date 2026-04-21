#include "LoadAudioResources.h"
#include "AudioRegistry.h"
#include "AudioManager.h"
#include "ResourceLoader.h"

bool LoadAudioResources(const std::string& dataRoot, AudioManager& audioManager)
{
    // Load audio metadata from JSON
    std::string registryPath = dataRoot + "/AudioRegistry.json";
    if (!AudioRegistry::LoadFromJson(registryPath))
    {
        return false;
    }

    // Convert AudioRegistry metadata into SDL_mixer handles and register with AudioManager
    return Game::ResourceLoader::LoadAllAudio(audioManager, dataRoot);
}