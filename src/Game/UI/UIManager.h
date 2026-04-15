#ifndef UIManager_h
#define UIManager_h

#include <memory>
#include <vector>
#include "ECS/System.h"

class UIScreen;

namespace Game
{
    class RendererSystem;
}

namespace ECS
{
    class InputSystem;
}

class UIManager : public ECS::System
{
public:
    UIManager()
        : ECS::System(ECS::SystemPhase::Render)
    {}
    
    ~UIManager();

    /// Inject ECS systems for UI coordination
    void SetInputSystem(ECS::InputSystem* inputSys);
    void SetRendererSystem(Game::RendererSystem* rendererSys);

    /// Push a new screen onto the stack (becomes active)
    void PushScreen(std::shared_ptr<UIScreen> screen);

    /// Pop the active screen from the stack
    void PopScreen();

    /// ECS System update (called by SystemManager)
    void Update(ECS::EntityRegistry& registry,
                ECS::ComponentManager& components,
                float dt) override;

    /// Access to injected systems for screens
    ECS::InputSystem* GetInputSystem() const { return inputSystem; }
    Game::RendererSystem* GetRendererSystem() const { return rendererSystem; }

private:
    /// Stack of UI screens (back = active)
    std::vector<std::shared_ptr<UIScreen>> screenStack;

    /// ECS system references for coordination
    ECS::InputSystem* inputSystem = nullptr;
    Game::RendererSystem* rendererSystem = nullptr;
};

#endif // UIManager_h