#include "PauseState.h"
#include <iostream>

PauseState::PauseState(SDL_Renderer* renderer)
    : m_renderer(renderer),
      titleFont(nullptr),
      menuFont(nullptr),
      selectedOption(0),
      nextState(GameState::NO_CHANGE),
      requestedAction(StateAction::NONE),
      prevUpPressed(false),
      prevDownPressed(false),
      prevConfirmPressed(false),
      prevPausePressed(false)
{
    m_menuOptions = {
        "Resume",
        "Restart Run",
        "Main Menu",
        "Quit Game"
    };
    // Stores pause options locally inside PauseState,
    // which keeps pause menu data owned by the pause feature and supports SRP.
}

PauseState::~PauseState()
{
    if (titleFont) {
        TTF_CloseFont(titleFont);
        titleFont = nullptr;
    }

    if (menuFont) {
        TTF_CloseFont(menuFont);
        menuFont = nullptr;
    }
    // Releases PauseState-owned font resources in one place,
    // which prevents leaks and keeps resource ownership clear.
}

void PauseState::Update(float deltaTime)
{
    (void)deltaTime;
    // PauseState intentionally does not advance gameplay,
    // which helps satisfy the requirement that the game freezes while paused.
}

void PauseState::Render(SDL_Renderer* renderer)
{
    (void)renderer;

    SDL_SetRenderDrawBlendMode(m_renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(m_renderer, 0, 0, 0, 160);

    SDL_Rect overlay = {0, 0, 800, 600};
    SDL_RenderFillRect(m_renderer, &overlay);
    // Draws a semi-transparent overlay so the gameplay remains visible but dimmed underneath,
    // which matches the pause-menu visual requirement.

    SDL_SetRenderDrawColor(m_renderer, 30, 30, 30, 230);
    SDL_Rect panel = {220, 120, 360, 320};
    SDL_RenderFillRect(m_renderer, &panel);
    // Draws a centered pause panel to clearly separate menu UI from gameplay visuals.

    SDL_SetRenderDrawColor(m_renderer, 255, 255, 255, 255);
    SDL_RenderDrawRect(m_renderer, &panel);
    // Gives the pause panel a visible border so the menu remains readable and distinct.

    SDL_Color titleColor = {255, 255, 255, 255};
    RenderTextCentered("PAUSED", titleFont, titleColor, 400, 150);
    // Renders the title to clearly communicate that gameplay is currently paused.

    for (int i = 0; i < static_cast<int>(m_menuOptions.size()); ++i)
    {
        SDL_Color textColor = (i == selectedOption)
            ? SDL_Color{255, 215, 0, 255}
            : SDL_Color{255, 255, 255, 255};
        // Uses a different color for the selected option,
        // which makes navigation feedback obvious to the player.

        RenderTextCentered(m_menuOptions[i], menuFont, textColor, 400, 220 + (i * 45));
        // Renders each menu option in a vertical list to match the acceptance criteria.
    }
}

void PauseState::HandleEvents(const Uint8* keys)
{
    bool upPressed = keys[SDL_SCANCODE_UP] || keys[SDL_SCANCODE_W];
    bool downPressed = keys[SDL_SCANCODE_DOWN] || keys[SDL_SCANCODE_S];
    bool confirmPressed = keys[SDL_SCANCODE_RETURN] || keys[SDL_SCANCODE_KP_ENTER] || keys[SDL_SCANCODE_SPACE];
    bool pausePressed = keys[SDL_SCANCODE_ESCAPE] || keys[SDL_SCANCODE_P];
    // Collects only the menu-related inputs needed by PauseState,
    // which keeps this state focused on pause-menu navigation and selection.

    if (upPressed && !prevUpPressed)
    {
        selectedOption = (selectedOption - 1 + static_cast<int>(m_menuOptions.size()))
            % static_cast<int>(m_menuOptions.size());
        // Moves selection upward with wrap-around,
        // which satisfies the menu navigation acceptance criteria.
    }

    if (downPressed && !prevDownPressed)
    {
        selectedOption = (selectedOption + 1) % static_cast<int>(m_menuOptions.size());
        // Moves selection downward with wrap-around,
        // which satisfies the menu navigation acceptance criteria.
    }

    if (pausePressed && !prevPausePressed)
    {
        nextState = GameState::PLAYING;
        requestedAction = StateAction::RESUME_GAME;
        // Allows ESC or P to resume instantly from pause,
        // which matches the exit-pause requirement while preserving current gameplay state.
    }

    if (confirmPressed && !prevConfirmPressed)
    {
        switch (selectedOption)
        {
            case 0:
                nextState = GameState::PLAYING;
                requestedAction = StateAction::RESUME_GAME;
                // Resume returns to the existing playing session,
                // which preserves the exact player and world state.
                break;

            case 1:
                nextState = GameState::PLAYING;
                requestedAction = StateAction::RESTART_RUN;
                // Restart requests a fresh gameplay session without making PauseState rebuild the world itself.
                break;

            case 2:
                nextState = GameState::MENU;
                requestedAction = StateAction::OPEN_MAIN_MENU;
                // Main Menu requests a state transition without directly manipulating the controller,
                // which keeps PauseState decoupled from application flow.
                break;

            case 3:
                nextState = GameState::NO_CHANGE;
                requestedAction = StateAction::QUIT_APPLICATION;
                // Quit requests a clean shutdown through the controller rather than calling SDL_Quit here,
                // which avoids mixing UI code with application lifecycle management.
                break;

            default:
                break;
        }
    }

    prevUpPressed = upPressed;
    prevDownPressed = downPressed;
    prevConfirmPressed = confirmPressed;
    prevPausePressed = pausePressed;
    // Saves previous input states so navigation and selection trigger once per press,
    // which prevents accidental repeated actions while keys are held.
}

void PauseState::OnEnter()
{
    std::cout << "Entering Pause State" << std::endl;

    selectedOption = 0;
    nextState = GameState::NO_CHANGE;
    requestedAction = StateAction::NONE;
    prevUpPressed = false;
    prevDownPressed = false;
    prevConfirmPressed = false;
    prevPausePressed = false;
    // Resets temporary pause-menu state on entry so every pause session starts cleanly and predictably.

    titleFont = TTF_OpenFont("Assets/Fonts/Groovy Pixel Demo.ttf", 40);
    if (!titleFont) {
        std::cerr << "Failed to load pause title font: " << TTF_GetError() << std::endl;
    }
    // Loads the pause title font only when the state becomes active,
    // which keeps font ownership local to this state.

    menuFont = TTF_OpenFont("Assets/Fonts/Groovy Pixel Demo.ttf", 24);
    if (!menuFont) {
        std::cerr << "Failed to load pause menu font: " << TTF_GetError() << std::endl;
    }
    // Loads the menu font for the pause options,
    // which keeps pause rendering resources self-contained.
}

void PauseState::OnExit()
{
    std::cout << "Exiting Pause State" << std::endl;

    nextState = GameState::NO_CHANGE;
    requestedAction = StateAction::NONE;
    prevUpPressed = false;
    prevDownPressed = false;
    prevConfirmPressed = false;
    prevPausePressed = false;
    // Clears transient pause state on exit so old inputs do not carry into the next state.
}

GameState PauseState::GetNextState() const
{
    return nextState;
    // Returns the requested next state without performing the transition directly,
    // which keeps state-transition execution in the controller where it belongs.
}

StateAction PauseState::GetRequestedAction() const
{
    return requestedAction;
    // Returns the requested pause outcome so the controller can decide what concrete action to perform.
}

void PauseState::RenderTextCentered(const std::string& text, TTF_Font* font, SDL_Color color, int centerX, int y)
{
    if (!font) {
        return;
    }
    // Guards against missing font resources so rendering fails safely instead of crashing.

    SDL_Surface* surface = TTF_RenderText_Solid(font, text.c_str(), color);
    if (!surface) {
        return;
    }
    // Builds a temporary text surface for this one draw call,
    // which keeps the implementation simple and low-risk for a small pause menu.

    SDL_Texture* texture = SDL_CreateTextureFromSurface(m_renderer, surface);
    if (!texture) {
        SDL_FreeSurface(surface);
        return;
    }
    // Converts the surface to a texture only for rendering the current text,
    // which avoids introducing a larger text caching system before it is needed.

    SDL_Rect rect = {
        centerX - surface->w / 2,
        y,
        surface->w,
        surface->h
    };

    SDL_RenderCopy(m_renderer, texture, nullptr, &rect);
    // Draws centered text so the pause menu remains visually balanced and easy to read.

    SDL_DestroyTexture(texture);
    SDL_FreeSurface(surface);
    // Frees temporary render resources immediately,
    // which keeps ownership simple and prevents leaks.
}