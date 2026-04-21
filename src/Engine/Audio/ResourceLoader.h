#pragma once

#include <string>

namespace Game
{
    class AudioManager;

    /**
     * ============================================================================
     * @file ResourceLoader.h
     * @brief Loads audio files from disk and registers SDL_mixer handles with AudioManager.
     *
     * OVERVIEW
     * --------
     * ResourceLoader performs all SDL_mixer file loading and handle registration.
     * It iterates AudioRegistry entries, loads WAV and OGG files via SDL_mixer,
     * and registers handles with AudioManager.
     *
     * RESPONSIBILITIES
     * -----------------
     * • Iterate AudioRegistry::GetAllSfx() and GetAllMusic()
     * • Load each file via Mix_LoadWAV() (SFX) and Mix_LoadMUS() (music)
     * • Register all handles with AudioManager via RegisterSFX() and RegisterMusic()
     *
     * NOT RESPONSIBILITIES
     * ----------------------
     * • JSON parsing (belongs to AudioRegistry)
     * • Metadata storage (belongs to AudioRegistry)
     *
     * ============================================================================
     */
    class ResourceLoader
    {
    public:
        /**
         * @brief Load all audio files from AudioRegistry and register with AudioManager.
         * @param audioManager Reference to the AudioManager to register handles with.
         * @param dataRoot Root directory path containing audio files.
         * @return true if all files loaded successfully, false otherwise.
         */
        static bool LoadAllAudio(AudioManager& audioManager, const std::string& dataRoot);
    };
} // namespace Game
