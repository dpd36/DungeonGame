// ECS/Components/CorpseComponent.h
#pragma once

#include <string>
#include "ECS/ComponentNamespaceGuard.h"

/**
 * Stores data needed to spawn a corpse for this entity.
 * spriteID: logical sprite identifier used by the loaded sprite registry/cache
 * animation: base corpse animation name (usually "dead")
 * spawned: flag indicating whether the corpse has been spawned
 */
namespace ECS
{
    struct CorpseComponent
    {
        std::string spriteID;    // e.g. "Goblin", "Barbarian", "Skeleton"
        std::string animation;   // e.g. "dead"
        bool spawned = false;
    };
}

ECS_REQUIRE_NAMESPACE(CorpseComponent);