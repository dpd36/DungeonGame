#include "Game/Player/AttackHitbox/AttackHitbox.h"
#include <iostream>

/**
 * AttackHitbox.cpp
 * ----------------
 * Pure logic version of the player's attack hitbox.
 *
 * Responsibilities:
 *   - activation / deactivation
 *   - lifetime timer
 *   - position relative to player
 *   - AABB data for collision checks
 *
 * Rendering has been removed; the engine-level Renderer may draw hitboxes
 * for debugging if desired.
 */

AttackHitbox::AttackHitbox()
    : x(0.0f), y(0.0f),
      w(HITBOX_WIDTH),
      h(HITBOX_HEIGHT),
      active(false),
      lifetime(HITBOX_LIFETIME),
      timer(0.0f)
{
}

void AttackHitbox::Activate()
{
    active = true;
    timer = lifetime;
}

void AttackHitbox::Deactivate()
{
    active = false;
    timer = 0.0f;
}

void AttackHitbox::Update(float deltaTime)
{
    if (!active)
        return;

    timer -= deltaTime;
    if (timer <= 0.0f)
        Deactivate();
}

// -----------------------------------------------------------------------------
// SetPosition
// PURPOSE:
//   Position the hitbox relative to the player's bounding box.
//   All parameters are pure floats (no SDL).
// -----------------------------------------------------------------------------
void AttackHitbox::SetPosition(
    float playerX, float playerY,
    float playerW, float playerH,
    bool facingRight)
{
    // Horizontal placement: to the right or left of the player
    if (facingRight)
        x = playerX + playerW;          // right side
    else
        x = playerX - w;                // left side

    // Vertical placement: centered on player's mid-height
    y = playerY + (playerH * 0.5f) - (h * 0.5f);
}
