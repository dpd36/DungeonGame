#ifndef MainMenuScreen_h
#define MainMenuScreen_h

#include "Game/UI/UIScreen.h"
#include "ECS/Systems/UIInputSystem.h"
#include <functional>

class MainMenuScreen : public UIScreen
{
    public:
    explicit MainMenuScreen(const char* name);

    // Set the callback invoked when the user selects "Start Game".
    void SetOnStartGame(std::function<void()> callback);

    // Set the callback invoked when the user selects "Settings".
    void SetOnSettings(std::function<void()> callback);

    // Set the callback invoked when the user selects "Credits".
    void SetOnCredits(std::function<void()> callback);

    // Set the callback invoked when the user selects "Exit".
    void SetOnExit(std::function<void()> callback);

    // The main menu has no "back" state — ESC must not dismiss it.
    virtual bool IsEscDismissible() const override { return false; }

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
        StartGame  = 0,
        Settings   = 1,
        Credits     = 2,
        Exit       = 3,
        Count
    };

    MenuItem selectedItem;
    std::function<void()> m_onStartGame;
    std::function<void()> m_onSettings;
    std::function<void()> m_onCredits;
    std::function<void()> m_onExit;

    void SelectPrevious();
    void SelectNext();
    void ActivateSelected();
};

#endif // MainMenuScreen_h