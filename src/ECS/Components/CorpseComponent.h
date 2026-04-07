// ECS/Components/CorpseComponent.h
#pragma once

#include <string>
#include "ECS/ComponentNamespaceGuard.h"

/**
 * Stores data needed to spawn a corpse for this entity.
 * spriteData: path to the SpriteData JSON (same as living entity)
 * animation: base death animation name (e.g., "death")
 */
namespace ECS
{
    struct CorpseComponent
    {
        std::string spriteData;  // e.g. "Assets/Sprites/Monsters/Goblin/goblin_sprites.json"
        std::string animation;   // e.g. "death"
    };
}

ECS_REQUIRE_NAMESPACE(CorpseComponent);