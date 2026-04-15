#pragma once
#include <string>

/* OVERVIEW
* ============================================================================
* AudioPlayback is the ONLY subsystem permitted to make SDL_mixer calls.
* It takes an AudioManager pointer, retrieves handles, and performs
* all actual audio playback, volume, and mute operations.
* It does NOT load files, parse JSON, or store audio handles.
* ============================================================================
*/
namespace Game
{
    class AudioManager;
    class AudioPlayback
    {
        public:
            explicit AudioPlayback(AudioManager* audiomanager);

            //==playback Methods====================================================================
            void PlaySFX(const std::string& id);
            void PlayMusic(const std::string& id);
            void StopMusic();
            void StopAllSFX();
            
            //==Volume Methods==================================================================
            void SetSFXVolume(int volume);
            void SetMusicVolume(int volume);
            void Mute();
            void Unmute();
            bool IsMuted() const;

        private:
            AudioManager* m_audioManager = nullptr;

            int m_sfxVolume     = 100;
            int m_musicVolume   = 100;
            bool m_muted        = false;
    };
}
