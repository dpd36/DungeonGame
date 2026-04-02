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
      prevPausePressed(false),
      prevMouseLeftPressed(false)
{
    // Buttons will be created in OnEnter when fonts are loaded
}

PauseState::~PauseState()
{
    m_buttons.clear();
    // UIButton destructors are called automatically when clearing the vector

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

void PauseState::CreateButtons()
{
    m_buttons.clear();
    // Clears previous buttons before creating new ones

    std::vector<std::string> buttonLabels = {
        "Resume",
        "Restart Run",
        "Main Menu",
        "Quit Game"
    };

    const int buttonWidth = 200;
    const int buttonHeight = 40;
    const int buttonStartX = 300;  // Center of panel (400) - half width (100)
    const int buttonStartY = 220;
    const int buttonSpacing = 50;

    for (int i = 0; i < static_cast<int>(buttonLabels.size()); ++i)
    {
        int buttonX = buttonStartX;
        int buttonY = buttonStartY + (i * buttonSpacing);

        auto button = std::make_unique<UIButton>(
            buttonX, buttonY, buttonWidth, buttonHeight,
            buttonLabels[i], menuFont, m_renderer
        );
        // Creates a UIButton for each menu option with precise positioning

        m_buttons.push_back(std::move(button));
        // Stores the button in the vector for rendering and interaction
    }
}

void PauseState::ExecuteMenuAction(int buttonIndex)
{
    switch (buttonIndex)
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

    // Render all buttons
    for (int i = 0; i < static_cast<int>(m_buttons.size()); ++i)
    {
        // Update button visual state based on selection
        if (i == selectedOption)
        {
            m_buttons[i]->SetState(ButtonState::HOVER);
        }
        else
        {
            m_buttons[i]->SetState(ButtonState::NORMAL);
        }
        // Uses button state to provide visual feedback for the selected option

        m_buttons[i]->Render(m_renderer);
        // Delegates rendering to the button, keeping PauseState focused on layout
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
        selectedOption = (selectedOption - 1 + static_cast<int>(m_buttons.size()))
            % static_cast<int>(m_buttons.size());
        // Moves selection upward with wrap-around,
        // which satisfies the menu navigation acceptance criteria.
    }

    if (downPressed && !prevDownPressed)
    {
        selectedOption = (selectedOption + 1) % static_cast<int>(m_buttons.size());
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
        ExecuteMenuAction(selectedOption);
        // Executes the action for the currently selected button
    }

    // Handle mouse interaction
    int mouseX, mouseY;
    Uint32 mouseState = SDL_GetMouseState(&mouseX, &mouseY);
    bool mouseLeftClick = mouseState & SDL_BUTTON(SDL_BUTTON_LEFT);

    if (mouseLeftClick && !prevMouseLeftPressed)
    {
        // Check which button was clicked
        for (int i = 0; i < static_cast<int>(m_buttons.size()); ++i)
        {
            if (m_buttons[i]->IsClicked(mouseX, mouseY))
            {
                selectedOption = i;
                // Updates selection to reflect the clicked button
                ExecuteMenuAction(i);
                // Immediately executes the action for the clicked button
                break;
            }
        }
    }
    else if (!mouseLeftClick)
    {
        // Update button hover states
        for (int i = 0; i < static_cast<int>(m_buttons.size()); ++i)
        {
            if (m_buttons[i]->IsHovered(mouseX, mouseY) && i != selectedOption)
            {
                selectedOption = i;
                // Updates selection based on mouse hover
            }
        }
    }

    prevUpPressed = upPressed;
    prevDownPressed = downPressed;
    prevConfirmPressed = confirmPressed;
    prevPausePressed = pausePressed;
    prevMouseLeftPressed = mouseLeftClick;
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
    prevMouseLeftPressed = false;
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

    CreateButtons();
    // Creates menu buttons now that fonts are loaded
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
    prevMouseLeftPressed = false;
    // Clears transient pause state on exit so old inputs do not carry into the next state.

    m_buttons.clear();
    // Clears buttons on exit to free resources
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