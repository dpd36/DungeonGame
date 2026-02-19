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
