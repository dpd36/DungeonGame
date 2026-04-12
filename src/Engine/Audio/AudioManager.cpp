#include "Engine/Audio/AudioManager.h"
#include "Engine/DebugSystem/DebugOverlay.h"

namespace Game
{
    bool AudioManager::Init()
    {
        if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMATION, 2, 2048) < 0)
        {
            DebugOverlay::Get().LogError(
                "audio",
                std::string("Mix_OpenAudio failed: ") + Mix_GetError()
            );
            return false;
        }
        m_Initialized = true; 
        DebugOverlay::Get().LogInfo("audio", "Audio Manager Initialized");
        return true;
    }
}