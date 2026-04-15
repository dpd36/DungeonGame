#ifndef DummyScreen_h
#define DummyScreen_h

#include "Game/UI/UIScreen.h"

/**
 * @brief A test screen that logs all Update/Render/Input calls.
 * Used for validating UIManager push/pop functionality.
 */
class DummyScreen : public UIScreen
{
public:
    DummyScreen(const char* name);
    virtual ~DummyScreen();

    virtual void OnEnter() override;
    virtual void OnExit() override;
    virtual void OnUpdate(float dT) override;
    virtual void OnInput(ECS::InputSystem* inputSystem) override;
    virtual void OnRender(Game::RendererSystem* rendererSystem) override;

private:
    const char* name;
};

#endif // DummyScreen_h
