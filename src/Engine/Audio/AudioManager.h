#pragma once

#include <string>
#include <unordered_map>
#include <SDL_mixer.h>

/**
 * ============================================================================
 * @file AudioManager.h
 * @brief Centralized loader, cache, and lifetime manager for audio assets.
 *
 * OVERVIEW
 * --------
 * AudioManager is the engine's unified audio manager. It ensures:
 *   • SFX and music are loaded once and cached by ID
 *   • All audio assets are freed cleanly on shutdown
 *   • SDL_mixer is initialized and torn down in one place
 *   • Volume and mute state are managed centrally
 *
 * ARCHITECTURAL ROLE
 * ------------------
 * • Mirrors TextureManager — same lifecycle and caching pattern
 * • ECS systems (AudioSystem) play sounds via:
 *       AudioManager::PlaySFX(id) / AudioManager::PlayMusic(id)
 * • Prevents duplicate loads and ensures deterministic audio ownership
 *
 * RESPONSIBILITIES
 * ----------------
 * • Initialize and shut down SDL_mixer
 * • Load WAV/OGG assets from disk
 * • Cache SFX (Mix_Chunk*) and music (Mix_Music*) by string ID
 * • Provide playback controls (play, stop, volume, mute)
 * • Free all audio assets during Shutdown()
 *
 * NON-RESPONSIBILITIES
 * --------------------
 * • Deciding which sounds to play (AudioSystem handles that)
 * • Parsing AudioRegistry.json (SystemLoader handles that)
 * • Asset path resolution (caller provides full path)
 *
 * DEBUG INTEGRATION
 * -----------------
 * • All logs routed through DebugOverlay (LogInfo / LogError)
 * • No std::cout or std::cerr
 *
 * LIFECYCLE
 * ---------
 * Init() is called during engine startup.
 * Shutdown() is called during engine teardown.
 *
 * ============================================================================
 */