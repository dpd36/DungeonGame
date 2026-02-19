#pragma once

class JumpController {
    public:
    static constexpr float COYOTE_TIME   = 0.15f;
    static constexpr float JUMP_BUFFER   = 0.10f;
    static constexpr float JUMP_CUT_MULT = 0.45f;

    JumpController() = default;

    void Update(float dt, bool isGrounded, bool jumpPressed, bool jumpHeld, float jumpForce, float& velocityY);

    private:
};