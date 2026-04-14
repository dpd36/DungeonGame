#include "Engine/Audio/AudioManager.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include <SDL_mixer.h>

/**
 * ============================================================================
 * @file AudioManager.cpp
 * @brief Runtime handle store and playback API for audio assets.
 *
 * OVERVIEW
 * --------
 * AudioManager does NOT load files or call SDL_mixer loading functions.
 * Handles are registered by ResourceLoader after loading.
 *
 * ============================================================================
 */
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

    void AudioManager::PlaySFX(const std::string& id)
    {
        if (m_muted) return;

        auto it = m_sfx.find(id);
        if (it == m_sfx.end())
        {
            DebugOverlay::Get().LogError("audio", "PlaySFX failed: no SFX with id '" + id + "'");
            return;
        }

        Mix_Chunk* chunk = static_cast<Mix_Chunk*>(it->second);
        Mix_VolumeChunk(chunk, m_sfxVolume);
        Mix_PlayChannel(-1, chunk, 0);
    }

    void AudioManager::PlayMusic(const std::string& id)
    {
        if (m_muted) return;

        auto it = m_music.find(id);
        if (it == m_music.end())
        {
            DebugOverlay::Get().LogError("audio", "PlayMusic failed: no music with id '" + id + "'");
            return;
        }

        Mix_Music* music = static_cast<Mix_Music*>(it->second);
        Mix_VolumeMusic(m_musicVolume);
        Mix_PlayMusic(music, -1);
    }

    void AudioManager::StopMusic()
    {
        Mix_HaltMusic();
    }

    void AudioManager::SetSFXVolume(int volume)
    {
        m_sfxVolume = std::clamp(volume, 0, MIX_MAX_VOLUME);
    }

    void AudioManager::SetMusicVolume(int volume)
    {
        m_musicVolume = std::clamp(volume, 0, MIX_MAX_VOLUME);
        Mix_VolumeMusic(m_musicVolume);
    }

    void AudioManager::Mute()
    {
        m_muted = true;
        Mix_VolumeMusic(0);
    }

    void AudioManager::Unmute()
    {
        m_muted = false;
        Mix_VolumeMusic(m_musicVolume);
    }

    bool AudioManager::IsMuted() const
    {
        return m_muted;
    }
} // namespace Game