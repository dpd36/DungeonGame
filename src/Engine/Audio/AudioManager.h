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

} 