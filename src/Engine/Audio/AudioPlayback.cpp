#include "Engine/Audio/AudioPlayback.h"
#include "Engine/Audio/AudioManager.h"
#include "Engine/DebugSystem/DebugOverlay.h"

#include <SDL_mixer.h>
#include <algorithm>

namespace Game
{
    AudioPlayback::AudioPlayback(AudioManager* audioManager)
        : m_audioManager(audioManager)
    {
    }

    void AudioPlayback::PlaySFX(int id)
    {
        if (!m_audioManager || m_muted)
            return;

        Mix_Chunk* chunk = static_cast<Mix_Chunk*>(m_audioManager->GetSFX(id));
        if (!chunk)
        {
            DebugOverlay::Get().LogError("audio",
                "PlaySFX failed: no SFX with id " + std::to_string(id));
            return;
        }

        Mix_VolumeChunk(chunk, m_sfxVolume);
        Mix_PlayChannel(-1, chunk, 0);
    }

    void AudioPlayback::PlayMusic(int id)
    {
        if (!m_audioManager || m_muted)
            return;

        Mix_Music* music = static_cast<Mix_Music*>(m_audioManager->GetMusic(id));
        if (!music)
        {
            DebugOverlay::Get().LogError("audio",
                "PlayMusic failed: no music with id " + std::to_string(id));
            return;
        }

        Mix_VolumeMusic(m_musicVolume);

        if (Mix_PlayMusic(music, -1) == -1)
        {
            DebugOverlay::Get().LogError("audio",
                "Mix_PlayMusic failed: " + std::string(Mix_GetError()));
        }
    }

    void AudioPlayback::StopMusic()
    {
        Mix_HaltMusic();
    }

    void AudioPlayback::StopAllSFX()
    {
        Mix_HaltChannel(-1);
    }

    void AudioPlayback::SetSFXVolume(int volume)
    {
        m_sfxVolume = std::clamp(volume, 0, MIX_MAX_VOLUME);
    }

    void AudioPlayback::SetMusicVolume(int volume)
    {
        m_musicVolume = std::clamp(volume, 0, MIX_MAX_VOLUME);
        Mix_VolumeMusic(m_musicVolume);
    }

    void AudioPlayback::Mute()
    {
        m_muted = true;
        Mix_VolumeMusic(0);
        Mix_HaltChannel(-1);
    }

    void AudioPlayback::Unmute()
    {
        m_muted = false;
        Mix_VolumeMusic(m_musicVolume);
    }

    bool AudioPlayback::IsMuted() const
    {
        return m_muted;
    }
}
