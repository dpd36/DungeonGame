#pragma once

#include <string>

class AudioManager;

//Loads metadata from AudioRegistry and registers SDL_mixer handles with AudioManager
bool LoadAudioResources(const std::string& dataRoot, AudioManager& audioManager);
