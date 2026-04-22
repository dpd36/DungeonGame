#pragma once

#include <string>

namespace Game
{
    class AudioManager;

    /**
     * ============================================================================
     * @file LoadAudioResources.h
     * @brief Orchestrates audio loading pipeline: registry -> SDL_mixer -> AudioManager.
     *
     * OVERVIEW
     * --------
     * LoadAudioResources performs the complete audio loading pipeline:
     * 1. Loads AudioRegistry.json from the provided path
     * 2. Iterates all SFX entries, loads files via SDL_mixer, registers with AudioManager
     * 3. Iterates all music entries, loads files via SDL_mixer, registers with AudioManager
     *
     * RESPONSIBILITIES
     * -----------------
     * - Load JSON registry metadata
     * - Iterate registry entries
     * - Build full paths from base dir + registry-relative paths
     * - Load audio files via SDL_mixer
     * - Register SDL_mixer handles with AudioManager
     *
     * NOT RESPONSIBILITIES
     * ----------------------
     * - Choosing base directories (SystemLoader provides absolute roots)
     * - Metadata storage (AudioRegistry owns the registry)
     *
     * @param registryPath Absolute path to AudioRegistry.json (resolved by SystemLoader)
     * @param audioFilesBaseDir Absolute base directory for audio files (resolved by SystemLoader)
     * @param audioManager Reference to AudioManager to register handles with
     * @return true if all files loaded successfully, false otherwise
     * ============================================================================
     */
    bool LoadAudioResources(const std::string& registryPath,
                            const std::string& audioFilesBaseDir,
                            AudioManager& audioManager);
} // namespace Game
