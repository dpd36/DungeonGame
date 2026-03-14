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
        MainMenuState(SDL_Renderer* renderer);
        ~MainMenuState();

        void Update(float deltaTime) override;
        void Render(SDL_Renderer* renderer) override;
        void HandleEvents(const Uint8* keys) override;

        void OnEnter() override;
        void OnExit() override;

        GameState GetNextState() const override;

    private:
        SDL_Renderer* m_renderer;
        TTF_Font* titleFont;
        TTF_Font* menuFont;

        std::vector<std::string> m_menuOptions;
        int selectedOption;
        GameState nextState;

        UIButton* startButton;
        UIButton* exitButton;

        bool prevUpPressed;
        bool prevDownPressed;
        bool prevSelectedPressed;
};

#endif // MAINMENUSTATE_H