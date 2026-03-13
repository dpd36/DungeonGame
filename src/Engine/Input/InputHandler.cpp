#include "Engine/Input/InputHandler.h"

#include <iostream>


InputHandler::InputHandler()
{
    keyBindings[Action::MoveLeft]  = SDL_SCANCODE_A;
    keyBindings[Action::MoveRight] = SDL_SCANCODE_D;
    keyBindings[Action::Jump]      = SDL_SCANCODE_SPACE;
    keyBindings[Action::AttackX]   = SDL_SCANCODE_X;
    keyBindings[Action::AttackC]   = SDL_SCANCODE_C;
    keyBindings[Action::AttackJ]   = SDL_SCANCODE_J;
    keyBindings[Action::AttackK]   = SDL_SCANCODE_K;

    for (const auto& pair : keyBindings) {
        previousState[pair.first] = false;
        currentState[pair.first]  = false;
    }

    // New flags for one-shot double-tap events
    dashLeftTriggeredThisFrame = false;
    dashRightTriggeredThisFrame = false;
}

void InputHandler::Update()
{
    const Uint8* keys = SDL_GetKeyboardState(NULL);

    // Reset one-shot flags every frame
    dashLeftTriggeredThisFrame = false;
    dashRightTriggeredThisFrame = false;

    // Update standard actions
    for (const auto& pair : keyBindings) {
        Action action = pair.first;
        SDL_Scancode scancode = pair.second;

        previousState[action] = currentState[action];
        currentState[action] = (keys[scancode] != 0);
    }

    Uint32 now = SDL_GetTicks();

    // LEFT double-tap debug
    bool moveLeftNow = IsMoveLeftDown();
    if (moveLeftNow && !prevMoveLeft) {
        if (lastLeftTapTime > 0 && (now - lastLeftTapTime < DOUBLE_TAP_WINDOW_MS)) {
            dashLeftTriggeredThisFrame = true;
            lastLeftTapTime = 0;
        } else {
            lastLeftTapTime = now;
        }
    }
    prevMoveLeft = moveLeftNow;

    // RIGHT double-tap debug
    bool moveRightNow = IsMoveRightDown();
    if (moveRightNow && !prevMoveRight) {
        if (lastRightTapTime > 0 && (now - lastRightTapTime < DOUBLE_TAP_WINDOW_MS)) {
            dashRightTriggeredThisFrame = true;
            lastRightTapTime = 0;
        } else {
            lastRightTapTime = now;
        }
    }
    prevMoveRight = moveRightNow;
}

bool InputHandler::IsMoveLeftDown() const
{
    auto it = currentState.find(Action::MoveLeft);
    bool aKey = (it != currentState.end()) && it->second;

    const Uint8* keys = SDL_GetKeyboardState(NULL);
    bool leftArrow = keys[SDL_SCANCODE_LEFT] != 0;

    return aKey || leftArrow;
}

bool InputHandler::IsMoveRightDown() const
{
    auto it = currentState.find(Action::MoveRight);
    bool dKey = (it != currentState.end()) && it->second;

    const Uint8* keys = SDL_GetKeyboardState(NULL);
    bool rightArrow = keys[SDL_SCANCODE_RIGHT] != 0;

    return dKey || rightArrow;
}

bool InputHandler::IsJumpDown() const
{
    auto it = currentState.find(Action::Jump);
    return (it != currentState.end()) && it->second;
}

bool InputHandler::IsJumpPressed() const
{
    auto currIt = currentState.find(Action::Jump);
    auto prevIt = previousState.find(Action::Jump);

    if (currIt == currentState.end() || prevIt == previousState.end()) {
        return false;
    }

    return currIt->second && !prevIt->second;
}

bool InputHandler::IsDashLeftTriggered()
{
    return dashLeftTriggeredThisFrame;
}

bool InputHandler::IsDashRightTriggered()
{
    return dashRightTriggeredThisFrame;
}

bool InputHandler::IsAttackXPressed() const
{
    auto currIt = currentState.find(Action::AttackX);
    auto prevIt = previousState.find(Action::AttackX);

    if (currIt == currentState.end() || prevIt == previousState.end()) {
        return false;
    }

    return currIt->second && !prevIt->second;
}

bool InputHandler::IsAttackCPressed() const
{
    auto currIt = currentState.find(Action::AttackC);
    auto prevIt = previousState.find(Action::AttackC);

    if (currIt == currentState.end() || prevIt == previousState.end()) {
        return false;
    }

    return currIt->second && !prevIt->second;
}

bool InputHandler::IsAttackJPressed() const
{
    auto currIt = currentState.find(Action::AttackJ);
    auto prevIt = previousState.find(Action::AttackJ);

    if (currIt == currentState.end() || prevIt == previousState.end()) {
        return false;
    }

    return currIt->second && !prevIt->second;
}

bool InputHandler::IsAttackKPressed() const 
{
    auto currIt = currentState.find(Action::AttackK);
    auto prevIt = previousState.find(Action::AttackK);

    if (currIt == currentState.end() || prevIt == previousState.end()) {
        return false;
    }

    return currIt->second && !prevIt->second;
}

bool InputHandler::IsAnyAttackPressed() const
{
    return IsAttackXPressed() || IsAttackCPressed() || IsAttackJPressed() || IsAttackKPressed();
}

void InputHandler::SetKeyBinding(Action action, SDL_Scancode key)
{
    keyBindings[action] = key;
    currentState[action] = false;
    previousState[action] = false;
}

SDL_Scancode InputHandler::GetKeyForAction(Action action) const
{
    auto it = keyBindings.find(action);
    return (it != keyBindings.end()) ? it->second : SDL_SCANCODE_UNKNOWN;
}