#include "ECS/Systems/AudioSystem.h"
#include "ECS/Components/SoundComponent.h"
#include "ECS/Components/DamageEventComponent.h"
#include "ECS/Components/HealthComponent.h"
#include "ECS/Components/PhysicsComponent.h"
#include "Engine/Audio/AudioManager.h"
#include <cmath>
#include "Engine/Core/Logging/Log.h"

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
                if (sound.onHit != 0)
                {
                    Log::Info("AudioSystem", "Playing onHit: %d for entity %d", sound.onHit, entity.id);
                    m_audioManager->PlaySFX(sound.onHit);
                }
            }

            // -----------------------------------------------------------------
            // onDeath — HealthComponent present and entity just died
            // -----------------------------------------------------------------
            if (components.Has<HealthComponent>(entity))
            {
                const auto& health = components.Get<HealthComponent>(entity);
                if (!health.alive && health.justDied && sound.onDeath != 0)
                {
                    Log::Info("AudioSystem", "Playing onDeath: %d for entity %d", sound.onDeath, entity.id);
                    m_audioManager->PlaySFX(sound.onDeath);
                    const_cast<ECS::HealthComponent&>(health).justDied = false;
                }
            }

            // -----------------------------------------------------------------
            // footstep — grounded and moving horizontally
            // -----------------------------------------------------------------
            if (components.Has<PhysicsComponent>(entity))
            {
                const auto& physics = components.Get<PhysicsComponent>(entity);
                const bool isMoving = std::abs(physics.vx) > 10.0f;
                if (physics.isGrounded && isMoving && sound.footstep != 0)
                {
                    Log::Info("AudioSystem", "Playing footstep: %d for entity %d", sound.footstep, entity.id);
                    m_audioManager->PlaySFX(sound.footstep);
                }
            }
        });
    }
}