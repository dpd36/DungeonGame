#ifndef UIScreen_h
#define UIScreen_h

#include <SDL.h>

class UIScreen
{
protected:
    UIScreen() = default;
    
public:
    virtual ~UIScreen() = default;
    virtual void Update(float dT) = 0;
    virtual void Render(SDL_Renderer* renderer) = 0;
    virtual bool HandleInput(const SDL_Event& event) = 0;
};

#endif // UIScreen_h