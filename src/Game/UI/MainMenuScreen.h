#ifndef MainMenuScreen_h
#define MainMenuScreen_h

#include "Game/UI/UIScreen.h"
#include "ECS/Systems/UIInputSystem.h"

class MainMenuScreen : public UIScreen
{
    public:
    explicit MainMenuScreen(const char* name);

    // Destructor logs destruction for debugging purposes.
    virtual ~MainMenuScreen();

    // ------------------------------------------------------------------------
    // Lifecycle: Enter
    // ------------------------------------------------------------------------
    // Logs that the screen has become active.
    virtual void OnEnter() override;

    // ------------------------------------------------------------------------
    // Lifecycle: Exit
    // ------------------------------------------------------------------------
    // Logs that the screen is being removed from the stack.
    virtual void OnExit() override;

    // ------------------------------------------------------------------------
    // Update
    // ------------------------------------------------------------------------
    // Logs per-frame update calls.
    virtual void OnUpdate(float dT) override;

    // ------------------------------------------------------------------------
    // Input Handling
    // ------------------------------------------------------------------------
    // Logs input events routed through the InputSystem.
    virtual void OnInput(ECS::UIInputSystem* inputSystem) override;

    // ------------------------------------------------------------------------
    // Rendering
    // ------------------------------------------------------------------------
    // Logs render calls. Does not draw anything.
    virtual void OnRender(Game::RendererSystem* rendererSystem) override;

private:
    enum class MenuItem
    {
        StartGame = 0,
        Settings = 1,
        Exit = 2,
        Credits = 3
    };

    MenuItem selectedItem;
 
    void SelectPrevious();
    void SelectNext();
    void ActivateSelected();
};

#endif // MainMenuScreen_h