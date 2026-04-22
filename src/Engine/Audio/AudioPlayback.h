#pragma once

/**
 * ============================================================================
 * @file AudioPlayback.h
 * @brief SDL_mixer playback layer for SFX + Music.
 *
 * OVERVIEW
 * --------
 * AudioPlayback is the ONLY subsystem allowed to call SDL_mixer.
 * It retrieves runtime handles from AudioManager and performs:
 *   - SFX playback
 *   - Music playback
 *   - Volume control
 *   - Mute/unmute
 *
 * It does NOT:
 *   - load files
 *   - parse JSON
 *   - store handles
 *   - resolve paths
 * ============================================================================
 */

namespace Game
{
    class AudioManager;

    class AudioPlayback
    {
    public:
        explicit AudioPlayback(AudioManager* audioManager);

        // Playback
        void PlaySFX(int id);
        void PlayMusic(int id);
        void StopMusic();
        void StopAllSFX();

        // Volume
        void SetSFXVolume(int volume);
        void SetMusicVolume(int volume);

        // Mute
        void Mute();
        void Unmute();
        bool IsMuted() const;

    private:
        AudioManager* m_audioManager = nullptr;

        int  m_sfxVolume   = 100;
        int  m_musicVolume = 100;
        bool m_muted       = false;
    };
}
