#ifndef UIManager_h
#define UIManager_h

#include <memory>
#include <vector>
#include <SDL.h>

class UIScreen;

class UIManager
{
public:
    UIManager();
    ~UIManager();

    /// Push a new screen onto the stack (becomes active)
    void PushScreen(std::shared_ptr<UIScreen> screen);

    /// Pop the active screen from the stack
    void PopScreen();

    /// Update the active screen
    void Update(float dT);

    /// Render the active screen
    void Render(SDL_Renderer* renderer);

    /// Handle input; returns true if consumed by UI
    bool HandleInput(const SDL_Event& event);

private:
    /// Stack of UI screens (back = active)
    std::vector<std::shared_ptr<UIScreen>> screenStack;
};

#endif // UIManager_h