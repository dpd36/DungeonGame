#pragma once

/**
 * AttackHitbox.h
 * --------------
 * Represents a temporary hitbox used for melee attacks.
 *
 * Lives in: Game/Player/AttackHitbox
 * Used by: CombatComponent, PlayerFSM, collision system.
 *
 * NOTE:
 *   This class is now pure logic. It contains no SDL, no rendering, and
 *   exposes simple float-based AABB data for collision checks.
 */

class AttackHitbox
{
public:
    AttackHitbox();
    ~AttackHitbox() = default;

    // Activate the hitbox for its full lifetime
    void Activate();

    // Immediately deactivate the hitbox
    void Deactivate();

    // Update lifetime timer
    void Update(float deltaTime);

    // Position the hitbox relative to the player's bounding box
    void SetPosition(
        float playerX, float playerY,
        float playerW, float playerH,
        bool facingRight
    );

    // Accessors
    bool IsActive() const { return active; }

    float GetX() const { return x; }
    float GetY() const { return y; }
    float GetW() const { return w; }
    float GetH() const { return h; }

private:
    // Float-based AABB hitbox
    float x = 0.0f;
    float y = 0.0f;
    float w = 0.0f;
    float h = 0.0f;

    bool active = false;
    float lifetime = 0.0f;
    float timer = 0.0f;

    // Tunables
    static constexpr float HITBOX_WIDTH  = 40.0f;
    static constexpr float HITBOX_HEIGHT = 20.0f;
    static constexpr float HITBOX_LIFETIME = 0.15f;
};
