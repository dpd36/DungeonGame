#ifndef INPUT_HANDLER_H
#define INPUT_HANDLER_H

#include <SDL2/SDL.h>
#include <unordered_map>
#include <cstdint>

enum class Action {
    MoveLeft,
    MoveRight,
    Jump,
    AttackX,  // X key
    AttackC,  // C key
    AttackJ,  // J key
    AttackK,  // K key
    // Future actions can be added here (e.g., Interact)
};

class InputHandler {
public:
    InputHandler();

    // Call once per frame
    void Update();

    // Movement queries
    bool IsMoveLeftDown() const;
    bool IsMoveRightDown() const;
    bool IsJumpDown() const;
    bool IsJumpPressed() const;

    // Double-tap dash detection
    bool IsDashLeftTriggered();
    bool IsDashRightTriggered();

    // Attack queries (check if any attack key is pressed)
    bool IsAttackXPressed() const;
    bool IsAttackCPressed() const;
    bool IsAttackJPressed() const;
    bool IsAttackKPressed() const;
    bool IsAnyAttackPressed() const;  // Helper: true if any attack key pressed
    bool IsAttackPressed() const { return IsAnyAttackPressed(); }


    // Rebinding support (for future menu)
    void SetKeyBinding(Action action, SDL_Scancode key);

    SDL_Scancode GetKeyForAction(Action action) const;

private:
    std::unordered_map<Action, SDL_Scancode> keyBindings;

    // Previous/current state for edge detection
    std::unordered_map<Action, bool> previousState;
    std::unordered_map<Action, bool> currentState;

    // Double-tap timing for left/right movement keys
    Uint32 lastLeftTapTime = 0;
    Uint32 lastRightTapTime = 0;

    // Track previous press state for double-tap
    bool prevMoveLeft = false;
    bool prevMoveRight = false;
    bool dashLeftTriggeredThisFrame = false;
    bool dashRightTriggeredThisFrame = false;

    static constexpr Uint32 DOUBLE_TAP_WINDOW_MS = 250;  // ms for double-tap
};

#endif // INPUT_HANDLER_H