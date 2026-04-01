#ifndef MAINMENUSTATE_H
#define MAINMENUSTATE_H

#include "IGameState.h"
#include "../Buttons/UIButton.h"
#include <vector>
#include <string>

// Forward declaration
class Renderer;

class MainMenuState : public IGameState
{
    public:
        MainMenuState(SDL_Window* window, Renderer* renderer);
        ~MainMenuState();

        void Update(float deltaTime) override;
        void Render(SDL_Renderer* sdlRenderer) override;
        void HandleEvents(const Uint8* keys) override;

        void OnEnter() override;
        void OnExit() override;

        GameState GetNextState() const override;
        StateAction GetRequestedAction() const override;

        // Accessors for Renderer to render UI elements
        UIButton* GetStartButton() const { return startButton; }
        UIButton* GetExitButton() const { return exitButton; }
        int GetSelectedOption() const { return selectedOption; }

    private:
        SDL_Window* window;
        Renderer* renderer;

        std::vector<std::string> m_menuOptions;
        int selectedOption;
        GameState nextState;
        StateAction requestedAction;

        UIButton* startButton;
        UIButton* exitButton;

        bool prevUpPressed;
        bool prevDownPressed;
        bool prevSelectedPressed;
        bool prevMouseLeftPressed;
};

#endif // MAINMENUSTATE_H