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

        void AudioManager::Shutdown()
    {
        for (auto& pair : m_SFX)
        {
            if (pair.second)
            {
                Mix_FreeChunk(pair.second);
            }
        }
        m_SFX.clear();

        for (auto& pair : m_Music)
        {
            if (pair.second)
            {
                Mix_FreeMusic(pair.second);
            }
        }
        m_Music.clear();

        Mix_CloseAudio();
        m_Initialized = false;
        DebugOverlay::Get().LogInfo("audio", "AudioManager shutdown complete");
    }
}