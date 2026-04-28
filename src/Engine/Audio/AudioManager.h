#pragma once

#include <unordered_map>

/**
 * ============================================================================
 * @file AudioManager.h
 * @brief Owns the SDL_mixer audio device and stores runtime audio handles.
 *
 * OVERVIEW
 * --------
 * AudioManager manages the full audio device lifecycle:
 *   Init() opens the device, Shutdown() frees all handles and closes it.
 *
 * RESPONSIBILITIES
 * ----------------
 * - Own the SDL_mixer audio device (open / close)
 * - Store SFX and Music handles keyed by integer ID
 * - Free all Mix_Chunk / Mix_Music handles on shutdown
 * - Provide lookup for AudioPlayback
 *
 * NON-RESPONSIBILITIES
 * --------------------
 * - JSON parsing          (AudioRegistry)
 * - File loading          (LoadAudioResources)
 * - SDL_mixer playback    (AudioPlayback)
 * ============================================================================
 */

namespace Game
{
    class AudioManager
    {
    public:
        using SfxHandle   = void*;
        using MusicHandle = void*;

        AudioManager() = default;
        ~AudioManager();

        // Lifecycle
        bool Init(int frequency = 44100, int channels = 2, int chunkSize = 2048);
        void Shutdown();

        // Registration
        void RegisterSFX(int id, SfxHandle handle);
        void RegisterMusic(int id, MusicHandle handle);

        // Lookup
        SfxHandle   GetSFX(int id) const;
        MusicHandle GetMusic(int id) const;
        void PlaySFX(int soundId);
        void PlayMusic(int musicId, int loops = -1);
        void StopMusic();

    private:
        std::unordered_map<int, SfxHandle>   m_sfx;
        std::unordered_map<int, MusicHandle>  m_music;
        bool m_initialized = false;
    };
}
