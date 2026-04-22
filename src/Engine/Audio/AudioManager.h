#pragma once

#include <unordered_map>

/**
 * ============================================================================
 * @file AudioManager.h
 * @brief Stores runtime audio handles (SFX + Music).
 *
 * OVERVIEW
 * --------
 * AudioManager is a pure runtime container for SDL_mixer handles.
 * It does NOT load files, parse JSON, or perform playback.
 *
 * RESPONSIBILITIES
 * ----------------
 * - Store SFX and Music handles keyed by integer ID
 * - Provide lookup for AudioPlayback
 *
 * NON-RESPONSIBILITIES
 * --------------------
 * - JSON parsing (AudioRegistry)
 * - File loading (LoadAudioResources)
 * - SDL_mixer playback (AudioPlayback)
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

        // Registration
        void RegisterSFX(int id, SfxHandle handle);
        void RegisterMusic(int id, MusicHandle handle);

        // Lookup
        SfxHandle   GetSFX(int id) const;
        MusicHandle GetMusic(int id) const;

    private:
        std::unordered_map<int, SfxHandle>   m_sfx;
        std::unordered_map<int, MusicHandle> m_music;
    };
}
