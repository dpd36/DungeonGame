#pragma once
#include <string>
#include <unordered_map>

/**
 * ============================================================================
 * @file AudioManager.h
 * @brief Runtime handle store and playback API for audio assets.
 *
 * OVERVIEW
 * --------
 * AudioManager stores runtime handles for SFX and music registered by
 * ResourceLoader. It provides playback, volume, and mute controls.
 * It does NOT load files, parse JSON, or call SDL_mixer directly.
 *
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

        // ── Registration ───────────────────────────────────────────────
        void RegisterSFX(const std::string& id, SfxHandle handle);
        void RegisterMusic(const std::string& id, MusicHandle handle);

        // ── Playback ───────────────────────────────────────────────────
        void PlaySFX(const std::string& id);
        void PlayMusic(const std::string& id);
        void StopMusic();

        // ── Volume ─────────────────────────────────────────────────────
        void SetSFXVolume(int volume);
        void SetMusicVolume(int volume);
        void Mute();
        void Unmute();
        bool IsMuted() const;

    private:
        std::unordered_map<std::string, SfxHandle>   m_sfx;
        std::unordered_map<std::string, MusicHandle> m_music;

        int  m_sfxVolume   = 100;
        int  m_musicVolume = 100;
        bool m_muted       = false;
    };
} 