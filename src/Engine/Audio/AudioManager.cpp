#include "Engine/Audio/AudioManager.h"
#include "Engine/DebugSystem/DebugOverlay.h"

namespace Game
{
    void AudioManager::RegisterSFX(int id, SfxHandle handle)
    {
        if (m_sfx.count(id))
        {
            DebugOverlay::Get().LogError("audio", "Duplicate SFX ID: " + std::to_string(id));
            return;
        }

        m_sfx[id] = handle;
        DebugOverlay::Get().LogInfo("audio", "Registered SFX: " + std::to_string(id));
    }

    void AudioManager::RegisterMusic(int id, MusicHandle handle)
    {
        if (m_music.count(id))
        {
            DebugOverlay::Get().LogError("audio", "Duplicate Music ID: " + std::to_string(id));
            return;
        }

        m_music[id] = handle;
        DebugOverlay::Get().LogInfo("audio", "Registered music: " + std::to_string(id));
    }

    AudioManager::SfxHandle AudioManager::GetSFX(int id) const
    {
        auto it = m_sfx.find(id);
        return (it != m_sfx.end()) ? it->second : nullptr;
    }

    AudioManager::MusicHandle AudioManager::GetMusic(int id) const
    {
        auto it = m_music.find(id);
        return (it != m_music.end()) ? it->second : nullptr;
    }
}
