#ifndef ATTACK_HITBOX_H
#define ATTACK_HITBOX_H

#include <SDL2/SDL.h>

class AttackHitbox {
public:
    AttackHitbox();
    ~AttackHitbox() = default;

    void Activate();
    void Deactivate();
    void Update(float deltaTime);
    void Render(SDL_Renderer* renderer) const;

    void SetPosition(const SDL_Rect& playerRect, bool facingRight);

    bool IsActive() const { return active; }

    const SDL_Rect& GetRect() const { return hitbox; }

private:
    SDL_Rect hitbox{0,0,0,0};
    bool active = false;
    float lifetime = 0.0f;
    float timer = 0.0f;

    // Tunables
    static constexpr float HITBOX_WIDTH = 40.0f;
    static constexpr float HITBOX_HEIGHT = 20.0f;
    static constexpr float HITBOX_LIFETIME = 0.15f;
};

#endif // ATTACK_HITBOX_H
