#ifndef UIManager_h
#define UIManager_h

#include <memory>
#include <vector>

class UIScreen;
struct InputSnapshot;

/**
 * @class UIManager
 * @brief Runtime overlay manager for UI screens.
 *
 * UIManager is NOT an ECS::System. It is a runtime overlay that:
 *   • Owns a stack of UI screens
 *   • Manages screen lifecycle (OnEnter/OnExit/OnUpdate)
 *   • Receives input events from InputSystem
 *   • Coordinates screen rendering
 *
 * Responsibilities:
 *   • Screen stack management (push/pop)
 *   • Screen lifecycle (OnEnter/OnExit)
 *   • Logic updates (OnUpdate) for active screen
 *   • Input delivery to active screen
 *   • Rendering coordination
 *
 * Non-Responsibilities:
 *   • Processing raw input events (InputSystem handles this)
 *   • Issuing draw commands (screens handle this via RendererSystem)
 *   • Game logic (screens handle this)
 */
class UIManager
{
public:
    UIManager() = default;
    ~UIManager();

    /// Push a new screen onto the stack (becomes active)
    void PushScreen(std::shared_ptr<UIScreen> screen);

    /// Pop the active screen from the stack
    void PopScreen();

    /// Runtime loop: Update screen logic
    void Update(float dt);

    /// Runtime loop: Render active screen
    void Render();

    /// Deliver input snapshot to active screen (called by InputSystem)
    void DeliverInput(const InputSnapshot& input);

private:
    /// Stack of UI screens (back = active)
    std::vector<std::shared_ptr<UIScreen>> screenStack;
};

#endif // UIManager_h