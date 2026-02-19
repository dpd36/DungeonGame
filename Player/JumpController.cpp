#include "JumpController.h"

void JumpController::Update(float dt, bool isGrounded, bool jumpPressed, bool jumpHeld, float jumpForce, float& velocityY){
    ResetCoyoteIfGrounded(isGrounded);
    BufferJump(jumpPressed);
    TryConsumeJump(isGrounded, jumpForce, velocityY);
    ApplyVariableJumpCut(jumpHeld, velocityY);
    TickTimers(dt);
    wasJumpHeld = jumpHeld;
}

void JumpController::ResetCoyoteIfGrounded(bool isGrounded){
    if (isGrounded) coyoteTimer = COYOTE_TIME;
}

void JumpController::BufferJump(bool jumpPressed){
    if (jumpPressed) jumpBufferTimer = JUMP_BUFFER;
}

void JumpController::TryConsumeJump(bool isGrounded, float jumpForce, float& velocityY)
{
    const bool canJump = (isGrounded || coyoteTimer > 0.0f);

    if (jumpBufferTimer > 0.0f && canJump)
    {
        velocityY = jumpForce;
        jumpBufferTimer = 0.0f;
        coyoteTimer = 0.0f;
    }
}
