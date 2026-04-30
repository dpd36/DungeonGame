#include "ECS/Systems/AudioSystem.h"
#include "ECS/Components/SoundComponent.h"
#include "Engine/Audio/AudioManager.h"
#include "Engine/Core/Logging/Log.h"

namespace ECS
{
    AudioSystem::AudioSystem(Game::AudioManager* audioManager)
        : System(SystemPhase::Logic)
        , m_audioManager(audioManager)
    {
    }

    void AudioSystem::Update(EntityRegistry&,
                             ComponentManager& components,
                             float dt)
    {
        if (!m_audioManager)
            return;

        components.ForEach<SoundComponent>([&](Entity entity, SoundComponent& sound)
        {
            // onHit
            if (sound.requestHit && sound.onHit != 0)
            {
                Log::Info("AudioSystem", "Playing onHit: %d for entity %d",
                          sound.onHit, entity.id);
                m_audioManager->PlaySFX(sound.onHit);
                sound.requestHit = false;
            }

            // onDeath
            if (sound.requestDeath && sound.onDeath != 0)
            {
                Log::Info("AudioSystem", "Playing onDeath: %d for entity %d",
                          sound.onDeath, entity.id);
                m_audioManager->PlaySFX(sound.onDeath);
                sound.requestDeath = false;
            }

            // footstep
            if (sound.requestFootstep && sound.footstep != 0)
            {
                Log::Info("AudioSystem", "Playing footstep: %d for entity %d",
                          sound.footstep, entity.id);
                m_audioManager->PlaySFX(sound.footstep);
                sound.requestFootstep = false;
            }
        });
    }
}