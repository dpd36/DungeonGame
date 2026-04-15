#pragma once 
#include <string>
#include <unordered_map>

/* OVERVIEW
* ============================================================================
* AudioManager stores runtime handles for SFX and music registered
* by ResourceLoader. It provides handle registration and lookup only.
* It does NOT load files, parse JSON, make SDL_mixer calls, or
* handle playback. All playback is delegated to AudioPlayback.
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

        // ── Lookup ─────────────────────────────────────────────────────
        SfxHandle   GetSFX(const std::string& id) const;
        MusicHandle GetMusic(const std::string& id) const;

    private:
        std::unordered_map<std::string, SfxHandle>   m_sfx;
        std::unordered_map<std::string, MusicHandle> m_music;
    };
}