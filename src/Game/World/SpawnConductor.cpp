/**
 * ============================================================================
 * @file SpawnConductor.cpp
 * @brief Converts SpawnRequest → ECS entities using the unified PMMMXX system.
 *
 * Responsibilities:
 *  - Interpret PMMMXX-encoded entity IDs (P = category, MMM = family, XX = level).
 *  - Look up preloaded metadata (EntityDataEntry) and JSON templates via SystemLoader.
 *  - Route spawn requests to the appropriate factory based on entity category
 *    (Player / Monster / Item / future categories).
 *  - Place spawned entities into the world at tile-based coordinates.
 *
 * Invariants:
 *  - No file I/O is performed here. All data comes from SystemLoader’s in-memory caches.
 *  - SpawnConductor does not own any resources; it orchestrates existing systems:
 *      - SystemLoader (data source)
 *      - EntityLoader (JSON → ECS construction)
 *      - Category-specific factories (MonsterFactory, PlayerFactory, ItemFactory, …)
 *  - PMMMXX encoding and EntityDataIndex must agree on category semantics.
 * ============================================================================
 */

#include "Game/World/SpawnConductor.h"
#include "Game/World/SpawnRequest.h"

#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"
#include "ECS/Components/TransformComponent.h"

#include "Game/Factories/MonsterFactory.h"
#include "Game/Factories/PlayerFactory.h"
// #include "Game/Factories/ItemFactory.h"     // future

#include "Game/World/EntityLoader.h"
#include "Game/System/SystemLoader/SystemLoader.h"   // for entity lookup

#include "Engine/Core/Logging/Log.h"
#include "Game/System/EntityDataEntry.h"
#include "Game/System/SystemLoader/LoadEntityDataIndex.h"
#include "Game/System/SystemLoader/LoadEntityTemplates.h"

namespace Game
{

void SpawnConductor::Execute(const SpawnRequest&    request,
                             ECS::EntityRegistry&   registry,
                             ECS::ComponentManager& components,
                             EntityLoader&          loader,
                             const SystemLoader&    systemLoader,
                             const Tilemap&         tilemap)
{
    // ----------------------------------------------------------------------
    // 0. Debug: verify SystemLoader state
    // ----------------------------------------------------------------------
    std::cout << "SpawnConductor: systemLoader.entityIndex size = "
              << systemLoader.entityIndex.GetAll().size() << "\n";

    // ----------------------------------------------------------------------
    // 1. Decode PMMMXX
    //
    //  P   = category (Player / Monster / Item / ...)
    //  MMM = family (e.g., specific monster, player class, item family)
    //  XX  = level / variant
    // ----------------------------------------------------------------------
    const int entityId = request.entityId;
    const int level    = request.level;

    const int categoryP = entityId / 100000;
    const int familyMMM = (entityId / 100) % 1000;

    // ----------------------------------------------------------------------
    // 2. Convert tile coordinates → world position
    // ----------------------------------------------------------------------
    const float worldX = static_cast<float>(request.gridX * tilemap.GetTileWidth());
    const float worldY = static_cast<float>(request.gridY * tilemap.GetTileHeight());

    // ----------------------------------------------------------------------
    // 3. Retrieve preloaded entity metadata + JSON template
    //
    //  All data must already be loaded by SystemLoader:
    //    - EntityDataIndex (metadata: name, category, paths, etc.)
    //    - Entity templates (parsed JSON configs)
    // ----------------------------------------------------------------------
    const EntityDataEntry* def = systemLoader.entityIndex.GetById(entityId);
    if (!def)
    {
        Log::Error("spawn", "Unknown entity ID %d", entityId);
        return;
    }

    const nlohmann::json* templateJson = systemLoader.GetEntityTemplate(entityId);
    if (!templateJson)
    {
        Log::Error("spawn", "Missing JSON template for entity ID %d", entityId);
        return;
    }

    // ----------------------------------------------------------------------
    // 4. Route to the appropriate factory based on category
    //
    //  Long-term design:
    //    - Player   → PlayerFactory (player-specific components, inventory, input hooks)
    //    - Monster  → MonsterFactory (AI, combat stats, behavior trees)
    //    - Item     → ItemFactory (pickup behavior, inventory representation)
    //    - Future P → dedicated factories (NPC, Trap, Projectile, etc.)
    //
    //  For now:
    //    - Monster uses MonsterFactory::Create (already implemented).
    //    - Player and Item use EntityLoader directly as a thin constructor.
    // ----------------------------------------------------------------------
    ECS::Entity entity;

    if (def->category == "Monster")
    {
        entity = MonsterFactory::Create(
            registry,
            components,
            loader,
            *def,
            *templateJson,
            level
        );
    }
    else if (def->category == "Player")
    {
        entity = PlayerFactory::Create(
            registry,
            components,
            loader,
            *def,
            *templateJson,
            level
        );
    }

    else if (def->category == "Item")
    {
        // TODO: replace with ItemFactory::Create when available.
        entity = loader.LoadFromJson(*templateJson);
    }
    else
    {
        Log::Error("spawn",
                   "Unsupported category '%s' for entity ID %d",
                   def->category.c_str(),
                   entityId);
        return;
    }

    if (!entity.IsValid())
    {
        Log::Error("spawn",
                   "Failed to create entity for ID %d (P=%d, MMM=%d, XX=%d)",
                   entityId, categoryP, familyMMM, level);
        return;
    }

    // ----------------------------------------------------------------------
    // 5. Apply world position
    //
    //  SpawnConductor is responsible for placing the entity in world space
    //  based on tile coordinates from the SpawnRequest.
    // ----------------------------------------------------------------------
    if (components.Has<ECS::TransformComponent>(entity))
    {
        auto& transform = components.Get<ECS::TransformComponent>(entity);
        transform.x = worldX;
        transform.y = worldY;

        Log::Info("spawn",
                  "Spawned entity %d at (%d,%d) [P=%d, MMM=%d, XX=%d, source=%d]",
                  entityId,
                  request.gridX, request.gridY,
                  categoryP, familyMMM, level,
                  static_cast<int>(request.source));
    }
    else
    {
        Log::Error("spawn", "Entity %d has no TransformComponent", entityId);
    }
}

} // namespace Game
