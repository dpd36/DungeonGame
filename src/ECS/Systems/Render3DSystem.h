#pragma once

#include "ECS/System.h"

#include "Engine/Math/Mat4.h"

#include <string>
#include <unordered_map>

namespace Engine
{
    class Camera3D;
    class Render3DBackend;
}

namespace Game
{
    class SystemLoader;
    struct ModelAsset;
}

namespace ECS
{
    class Render3DSystem : public System
    {
    public:
        Render3DSystem();

        void SetBackend(Engine::Render3DBackend* backend) { m_backend = backend; }
        void SetCamera3D(Engine::Camera3D* camera) { m_camera = camera; }
        void SetSystemLoader(Game::SystemLoader* systemLoader) { m_systemLoader = systemLoader; }

        void Update(EntityRegistry& registry,
                    ComponentManager& components,
                    float dt) override;

    private:
        bool EnsureProgram();
        const Game::ModelAsset* GetOrLoadModel(const std::string& modelPath);
        Engine::Mat4 BuildModelMatrix(const ECS::Entity& entity,
                                      ComponentManager& components) const;

    private:
        Engine::Render3DBackend* m_backend = nullptr;
        Engine::Camera3D* m_camera = nullptr;
        Game::SystemLoader* m_systemLoader = nullptr;
        std::unordered_map<std::string, Game::ModelAsset> m_modelCache;
        unsigned int m_program = 0;
        int m_viewProjectionLocation = -1;
        int m_modelLocation = -1;
        std::size_t m_lastDrawableCount = static_cast<std::size_t>(-1);
    };
}