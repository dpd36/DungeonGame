#ifndef MOVE_INPUT_H
#define MOVE_INPUT_H

struct MoveInput
{
    bool left = false;
    bool right = false;
    bool jumpHeld = false;
    bool jumpPressed = false;

    float horizontal = 0.0f;
};

#endif
