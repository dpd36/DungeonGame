#pragma once

#include "ECS/System.h"
#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"

namespace Game { class AudioManager; }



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