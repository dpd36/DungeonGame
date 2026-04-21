#include "LoadAudioResources.h"
#include "AudioRegistry.h"
#include "AudioManager.h"

bool LoadAudioResources(const std::string& dataRoot, AudioManager& audioManager)
{
    // Load audio metadata from JSON
    std::string registryPath = dataRoot + "/AudioRegistry.json";
    return AudioRegistry::LoadFromJson(registryPath);
}