#include "Engine/Audio/AudioManager.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include <filesystem>
#include <algorithm>

namespace Game
{
    bool AudioManager::Init()
    {
        if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0)
        {
            DebugOverlay::Get().LogError(
                "audio",
                std::string("Mix_OpenAudio failed: ") + Mix_GetError()
            );
            return false;
        }
        m_Initialized = true;
        DebugOverlay::Get().LogInfo("audio", "AudioManager initialized");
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

        Mix_Chunk* AudioManager::LoadSFX(const std::string& id, const std::string& path)
    {
        auto it = m_SFX.find(id);
        if (it != m_SFX.end())
        {
            DebugOverlay::Get().LogError("audio", "Duplicate SFX ID: '" + id + "'");
            return it->second;
        }

        if (!std::filesystem::exists(path))
        {
            DebugOverlay::Get().LogError("audio", "SFX file does not exist: " + path);
            return nullptr;
        }

        Mix_Chunk* chunk = Mix_LoadWAV(path.c_str());
        if (!chunk)
        {
            DebugOverlay::Get().LogError("audio", "Failed to load SFX '" + path + "': " + Mix_GetError());
            return nullptr;
        }

        m_SFX[id] = chunk;
        DebugOverlay::Get().LogInfo("audio", "Loaded SFX: " + id);
        return chunk;
    }

    Mix_Music* AudioManager::LoadMusic(const std::string& id, const std::string& path)
    {
        auto it = m_Music.find(id);
        if (it != m_Music.end())
        {
            DebugOverlay::Get().LogError("audio", "Duplicate Music ID: '" + id + "'");
            return it->second;
        }

        if (!std::filesystem::exists(path))
        {
            DebugOverlay::Get().LogError("audio", "Music file does not exist: " + path);
            return nullptr;
        }

        Mix_Music* music = Mix_LoadMUS(path.c_str());
        if (!music)
        {
            DebugOverlay::Get().LogError("audio", "Failed to load music '" + path + "': " + Mix_GetError());
            return nullptr;
        }

        m_Music[id] = music;
        DebugOverlay::Get().LogInfo("audio", "Loaded music: " + id);
        return music;
    }

    Mix_Chunk* AudioManager::GetSFX(const std::string& id) const
    {
        auto it = m_SFX.find(id);
        if (it != m_SFX.end()) return it->second;
        return nullptr;
    }

    Mix_Music* AudioManager::GetMusic(const std::string& id) const
    {
        auto it = m_Music.find(id);
        if (it != m_Music.end()) return it->second;
        return nullptr;
    }

    void AudioManager::PlaySFX(const std::string& id)
    {
        if (m_Muted) return;

        Mix_Chunk* chunk = GetSFX(id);
        if (!chunk)
        {
            DebugOverlay::Get().LogError("audio", "PlaySFX failed: no SFX with id '" + id + "'");
            return;
        }

        Mix_VolumeChunk(chunk, m_SFXVolume);
        Mix_PlayChannel(-1, chunk, 0);
    }

    void AudioManager::PlayMusic(const std::string& id)
    {
        if (m_Muted) return;

        Mix_Music* music = GetMusic(id);
        if (!music)
        {
            DebugOverlay::Get().LogError("audio", "PlayMusic failed: no music with id '" + id + "'");
            return;
        }

        Mix_VolumeMusic(m_MusicVolume);
        Mix_PlayMusic(music, -1);
    }

    void AudioManager::StopMusic()
    {
        Mix_HaltMusic();
    }

    void AudioManager::SetSFXVolume(int volume)
    {
        m_SFXVolume = std::clamp(volume, 0, MIX_MAX_VOLUME);
    }

    void AudioManager::SetMusicVolume(int volume)
    {
        m_MusicVolume = std::clamp(volume, 0, MIX_MAX_VOLUME);
        Mix_VolumeMusic(m_MusicVolume);
    }

    void AudioManager::Mute()
    {
        m_Muted = true;
        Mix_VolumeMusic(0);
    }

    void AudioManager::Unmute()
    {
        m_Muted = false;
        Mix_VolumeMusic(m_MusicVolume);
    }

    bool AudioManager::IsMuted() const
    {
        return m_Muted;
    }
}