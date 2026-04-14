#pragma once
#include <string>

namespace Game
{
    class AudioManager;
    class AudioPlayback
    {
        public:
            explicit AudioPlayback(AudioManager* audiomanager);

            //==playback Methods====================================================================
            void PlaySFX(const std::string& id);
            void playMusic(const std::string& id);
            void StopMusic();
            
            //==Volume Methods==================================================================
            void setSFXVolume(int volume);
            void setMusicVolume(int volume);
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
