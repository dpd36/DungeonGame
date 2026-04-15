#ifndef UIScreen_h
#define UIScreen_h

namespace Game
{
    class RendererSystem;
}

namespace ECS
{
    class InputSystem;
}

class UIScreen
{
protected:
    UIScreen() = default;
    
public:
    virtual ~UIScreen() = default;
    
    /// Called when screen is pushed onto stack
    virtual void OnEnter() {}
    
    /// Called when screen is popped from stack
    virtual void OnExit() {}
    
    /// Update screen logic
    virtual void OnUpdate(float dT) = 0;
    
    /// Handle input through InputSystem
    virtual void OnInput(ECS::InputSystem* inputSystem) {}
    
    /// Render screen through RendererSystem
    virtual void OnRender(Game::RendererSystem* rendererSystem) = 0;
};

#endif // UIScreen_h