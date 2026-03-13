#include "Game/Player/AttackHitbox/AttackHitbox.h"
#include <SDL2/SDL.h>


AttackHitbox::AttackHitbox()
{
    hitbox.w = static_cast<int>(HITBOX_WIDTH);
    hitbox.h = static_cast<int>(HITBOX_HEIGHT);
    active = false;
    lifetime = HITBOX_LIFETIME;
    timer = 0.0f;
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
    if (!active) return;

    timer -= deltaTime;
    if (timer <= 0.0f) {
        Deactivate();
    }
}

void AttackHitbox::Render(SDL_Renderer* renderer) const
{
    if (!active || !renderer) return;

    // Debug draw: magenta rectangle
    SDL_SetRenderDrawColor(renderer, 255, 0, 255, 160);
    SDL_RenderFillRect(renderer, &hitbox);
}

void AttackHitbox::SetPosition(const SDL_Rect& playerRect, bool facingRight)
{
    // Place the hitbox to the side of the player's center
    if (facingRight) {
        hitbox.x = playerRect.x + playerRect.w;
    } else {
        hitbox.x = playerRect.x - static_cast<int>(HITBOX_WIDTH);
    }

    // Align vertically roughly centered on player's mid-height
    hitbox.y = playerRect.y + (playerRect.h / 2) - (hitbox.h / 2);
}
