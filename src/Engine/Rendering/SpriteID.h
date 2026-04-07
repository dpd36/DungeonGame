#pragma once

/**
 * SpriteID
 * --------
 * Identifies which sprite/animation set an entity uses.
 *
 * This is intentionally simple:
 *   - Each entity has exactly one SpriteID.
 *   - SpriteID maps to a JSON file in Assets/SpriteData/.
 *   - SpriteDataLoader loads the animations for that SpriteID.
 *
 * Example:
 *   SpriteID::PlayerBarbarian  ->  Assets/SpriteData/player.json
 *   SpriteID::EnemySlime       ->  Assets/SpriteData/enemy_slime.json
 *
 * This keeps the system clean, explicit, and data-driven.
 */

namespace Game
{
    enum class SpriteID
    {
        None = 0,

        // Player characters
        PlayerBarbarian,

        // Enemies
        EnemySlime,

        // Items
        ItemGoldSmall,
        ItemHealthPotionSmall,

        // Add more as needed...
    };
} // namespace Game
