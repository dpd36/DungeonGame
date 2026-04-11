#ifndef UIScreen_h
#define UIScreen_h

class UIScreen
{
protected:
    UIScreen();
    
public:
    virtual ~UIScreen();
    virtual void Update(float dT) = 0;
    virtual void Render(SDL_Renderer* renderer) = 0;
    virtual bool HandleInput(const SDL_Event& event) = 0;
};

#endif // UIScreen_h