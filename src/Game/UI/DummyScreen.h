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

    virtual void Update(float dT) override;
    virtual void Render(SDL_Renderer* renderer) override;
    virtual bool HandleInput(const SDL_Event& event) override;

private:
    const char* name;
};

#endif // DummyScreen_h
