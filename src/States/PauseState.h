#ifndef PAUSESTATE_H
#define PAUSESTATE_H

#include "IGameState.h"
#include "../Buttons/UIButton.h"
#include <SDL2/SDL_ttf.h>
#include <string>
#include <vector>
#include <memory>

class PauseState : public IGameState
{
public:
    explicit PauseState(SDL_Renderer* renderer);
    ~PauseState() override;

    void Update(float deltaTime) override;
    void Render(SDL_Renderer* renderer) override;
    void HandleEvents(const Uint8* keys) override;

    void OnEnter() override;
    void OnExit() override;

    GameState GetNextState() const override;
    StateAction GetRequestedAction() const override;

private:
    SDL_Renderer* m_renderer;
    TTF_Font* titleFont;
    TTF_Font* menuFont;

    std::vector<std::unique_ptr<UIButton>> m_buttons;
    int selectedOption;

    GameState nextState;
    StateAction requestedAction;

    bool prevUpPressed;
    bool prevDownPressed;
    bool prevConfirmPressed;
    bool prevPausePressed;
    bool prevMouseLeftPressed;

    void CreateButtons();
    void ExecuteMenuAction(int buttonIndex);
    void RenderTextCentered(const std::string& text, TTF_Font* font, SDL_Color color, int centerX, int y);
    // Centralizes text drawing for this menu only,
    // which keeps PauseState self-contained and avoids spreading UI code across the project.
};

#endif // PAUSESTATE_H