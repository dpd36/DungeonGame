#ifndef MAINMENUSTATE_H
#define MAINMENUSTATE_H

#include "IGameState.h"
#include "../Buttons/UIButton.h"
#include <vector>
#include <SDL2/SDL_ttf.h>
#include <string>

class MainMenuState : public IGameState
{
    public:
        MainMenuState(SDL_Window* window, SDL_Renderer* renderer);
        ~MainMenuState();

        void Update(float deltaTime) override;
        void Render(SDL_Renderer* renderer) override;
        void HandleEvents(const Uint8* keys) override;

        void OnEnter() override;
        void OnExit() override;

        GameState GetNextState() const override;
        StateAction GetRequestedAction() const override;
        // Allows MainMenuState to satisfy the shared state contract without adding controller knowledge.

    private:
        SDL_Window* window;
        SDL_Renderer* m_renderer;
        TTF_Font* titleFont;
        TTF_Font* menuFont;

        std::vector<std::string> m_menuOptions;
        int selectedOption;
        GameState nextState;
        StateAction requestedAction;

        UIButton* startButton;
        UIButton* exitButton;

        SDL_Texture* titleTexture;

        bool prevUpPressed;
        bool prevDownPressed;
        bool prevSelectedPressed;
        bool prevMouseLeftPressed;

        void renderText(const char* text, TTF_Font* font, SDL_Color color, int x, int y, SDL_Renderer* renderer);
};

#endif // MAINMENUSTATE_H