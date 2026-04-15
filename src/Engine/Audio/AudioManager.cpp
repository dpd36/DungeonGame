#include "Engine/Audio/AudioManager.h"
#include "Engine/DebugSystem/DebugOverlay.h"

namespace Game
{
    void AudioManager::RegisterSFX(const std::string& id, SfxHandle handle)
    {
        if (m_sfx.count(id))
        {
            DebugOverlay::Get().LogError("audio", "Duplicate SFX ID: '" + id + "'");
            return;
        }
        m_sfx[id] = handle;
        DebugOverlay::Get().LogInfo("audio", "Registered SFX: " + id);
    }

    void AudioManager::RegisterMusic(const std::string& id, MusicHandle handle)
    {
        if (m_music.count(id))
        {
            DebugOverlay::Get().LogError("audio", "Duplicate Music ID: '" + id + "'");
            return;
        }
        m_music[id] = handle;
        DebugOverlay::Get().LogInfo("audio", "Registered music: " + id);
    }


    AudioManager::SfxHandle AudioManager::GetSFX(const std::string& id) const
    {
        auto it = m_sfx.find(id);
        if (it != m_sfx.end()) return it->second;
        return nullptr;
    }

    AudioManager::MusicHandle AudioManager::GetMusic(const std::string& id) const
    {
        auto it = m_music.find(id);
        if (it != m_music.end()) return it->second;
        return nullptr;
    }
} // namespace Game