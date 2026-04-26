#pragma once

#include "ECS/System.h"
#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"

namespace Game { class AudioManager; }

/**
 * ============================================================================
 * @file AudioSystem.h
 * @brief ECS system that triggers audio playback based on component events.
 *
 * OVERVIEW
 * --------
 * AudioSystem is the only ECS system permitted to call AudioManager.
 * It reads SoundComponent data and event components each frame and
 * delegates all playback to AudioManager.
 *
 * RESPONSIBILITIES
 * ----------------
 * - Iterate entities with SoundComponent
 * - Detect DamageEventComponent → trigger onHit
 * - Detect HealthComponent::alive == false → trigger onDeath
 * - Detect horizontal movement while grounded → trigger footstep
 *
 * NON-RESPONSIBILITIES
 * --------------------
 * - No SDL_mixer calls
 * - No file I/O
 * - No JSON parsing
 * - No playback logic (delegated to AudioManager)
 * ============================================================================
 */

namespace ECS
{
    class AudioSystem : public System
    {
    public:
        explicit AudioSystem(Game::AudioManager* audioManager);

        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override;

        void FixedUpdate(EntityRegistry&, ComponentManager&, float) override {}

    private:
        Game::AudioManager* m_audioManager = nullptr;
    };
}