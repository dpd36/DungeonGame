#include "Engine/Audio/AudioManager.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include "Engine/Core/Logging/Log.h"
#include <SDL_mixer.h>

namespace Game
{
    AudioManager::~AudioManager()
    {
        Shutdown();
    }

    bool AudioManager::Init(int frequency, int channels, int chunkSize)
    {
        if (m_initialized)
            return true;

        if (Mix_OpenAudio(frequency, MIX_DEFAULT_FORMAT, channels, chunkSize) < 0)
        {
            DebugOverlay::Get().LogError("audio",
                "Failed to open audio device: " + std::string(Mix_GetError()));
            return false;
        }

        m_initialized = true;
        DebugOverlay::Get().LogInfo("audio", "Audio device opened");
        return true;
    }

    void AudioManager::Shutdown()
    {
        if (!m_initialized)
            return;

        for (auto& [id, handle] : m_sfx)
        {
            if (handle)
                Mix_FreeChunk(static_cast<Mix_Chunk*>(handle));
        }
        m_sfx.clear();

        for (auto& [id, handle] : m_music)
        {
            if (handle)
                Mix_FreeMusic(static_cast<Mix_Music*>(handle));
        }
        m_music.clear();

        Mix_CloseAudio();
        m_initialized = false;
        DebugOverlay::Get().LogInfo("audio", "Audio device closed");
    }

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

    void AudioManager::PlaySFX(int soundId)
    {
        if (!m_initialized)
            return;

        auto it = m_sfx.find(soundId);
        if (it == m_sfx.end() || !it->second)
            return;

        Mix_Chunk* chunk = static_cast<Mix_Chunk*>(it->second);
        Mix_PlayChannel(-1, chunk, 0);
    }

    void AudioManager::PlayMusic(int musicId, int loops)
    {
        if (!m_initialized)
            return;

        auto it = m_music.find(musicId);
        if (it == m_music.end() || !it->second)
        {
            Log::Info("AudioManager", "PlayMusic: ID %d not found in m_music", musicId);
            return;
        }

        Log::Info("AudioManager", "PlayMusic: playing ID %d", musicId);
        Mix_Music* music = static_cast<Mix_Music*>(it->second);
        Mix_PlayMusic(music, loops);
    }

    void AudioManager::StopMusic()
    {
        Mix_HaltMusic();
    }

} // namespace Game