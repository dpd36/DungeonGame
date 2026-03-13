#ifndef MAINMENUSTATE_H
#define MAINMENUSTATE_H

#include "IGameState.h"
#include <vector>
#include <SDL2/SDL_ttf.h>
#include <string>

class MainMenuState : public IGameState
{
    public:
        MainMenuState(SDL_Renderer* renderer);
        ~MainMenuState();

        void update(float deltaTime) override;
        void render(SDL_Renderer* renderer) override;
        void handleEvents(const Uint8 keys) override;

        void onEnter() override;
        void onExit() override;

        GameState GetNextState() const override;

    private:
        SDL_Renderer* m_renderer;
        TTF_Font* titleFont;
        TTF_Font* menuFont;

        std::vector<std::string> m_menuOptions;
        int selectedOption;
        GameState nextState;

        bool prevUpPressed;
        bool prevDownPressed;
        bool prevSelectedPressed;
};

#endif // MAINMENUSTATE_H