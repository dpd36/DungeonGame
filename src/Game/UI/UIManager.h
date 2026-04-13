#ifndef UIManager_h
#define UIManager_h

class UIManager
{
public:
    UIManager();
    ~UIManager();

private:
    void PushScreen(std::shared_ptr<UIScreen> s);
    void PopScreen();
    void Update(float dT);
    void Render(SDL_Renderer* renderer);
    bool HandleInput(const SDL_Event& event);
}

#endif // UIManager_h