#include "ECS/Systems/AudioSystem.h"

#include "ECS/Components/SoundComponent.h"
#include "ECS/Components/DamageEventComponent.h"
#include "ECS/Components/HealthComponent.h"
#include "ECS/Components/PhysicsComponent.h"
#include "Engine/Audio/AudioManager.h"

#include <cmath>

namespace ECS
{
    AudioSystem::AudioSystem(Game::AudioManager* audioManager)
        : System(SystemPhase::Logic)
        , m_audioManager(audioManager)
    {
    }

    void AudioSystem::Update(EntityRegistry& registry,
                             ComponentManager& components,
                             float dt)
    {
        if (!m_audioManager)
            return;

        components.ForEach<SoundComponent>([&](Entity entity, SoundComponent& sound)
        {
            // -----------------------------------------------------------------
            // onHit — DamageEventComponent present
            // -----------------------------------------------------------------
            if (components.Has<DamageEventComponent>(entity))
            {
                if (!sound.onHit.empty())
                    m_audioManager->PlaySFX(sound.onHit);
            }

            // -----------------------------------------------------------------
            // onDeath — HealthComponent present and entity just died
            // -----------------------------------------------------------------
            if (components.Has<HealthComponent>(entity))
            {
                const auto& health = components.Get<HealthComponent>(entity);
                if (!health.alive && health.justDied && !sound.onDeath.empty())
                    m_audioManager->PlaySFX(sound.onDeath);
            }

            // -----------------------------------------------------------------
            // footstep — grounded and moving horizontally
            // -----------------------------------------------------------------
            if (components.Has<PhysicsComponent>(entity))
            {
                const auto& physics = components.Get<PhysicsComponent>(entity);
                const bool isMoving = std::abs(physics.vx) > 10.0f;

                if (physics.isGrounded && isMoving && !sound.footstep.empty())
                    m_audioManager->PlaySFX(sound.footstep);
            }
        });
    }
}