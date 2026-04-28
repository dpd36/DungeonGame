/**
 * ============================================================================
 * @file SpawnConductor.cpp
 * @brief Converts SpawnRequest → ECS entities using the unified PMMMXX system.
 *
 * ARCHITECTURAL ROLE
 * ------------------
 * SpawnConductor is the *activation layer* of the entity pipeline.
 *
 * It is responsible for:
 *   • Creating the ECS entity ID (registry.Create())
 *   • Decoding PMMMXX
 *   • Retrieving metadata + templates
 *   • Routing to the correct factory
 *   • Passing the entity ID into the factory
 *   • Placing the entity in world space
 *
 * Factories DO NOT create entities.
 * EntityLoader DOES NOT create entities.
 * Only EntityRegistry::Create() creates entities.
 * ============================================================================
 */

#include "SpawnConductor.h"
#include "Game/World/SpawnRequest.h"

#include "ECS/EntityRegistry.h"
#include "ECS/ComponentManager.h"
#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/PickupComponent.h"

#include "Game/Factories/MonsterFactory.h"
#include "Game/Factories/PlayerFactory.h"
#include "Game/Factories/ProjectileFactory.h"

#include "Game/World/EntityLoader.h"
#include "Game/System/SystemLoader/SystemLoader.h"

#include "Engine/Core/Logging/Log.h"
#include "Game/System/EntityDataEntry.h"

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
    // 1. Create the ECS entity ID (the ONLY place this happens)
    // ----------------------------------------------------------------------
    ECS::Entity entity = registry.Create();

    // ----------------------------------------------------------------------
    // 2. Decode PMMMXX
    // ----------------------------------------------------------------------
    const int entityId = request.entityId;
    const int level    = request.level;

    const int categoryP = entityId / 100000;
    const int familyMMM = (entityId / 100) % 1000;

    // 3. Convert spawn request position.
    // Runtime drops/projectiles may request exact world-space placement.
    // Static/direct chunk spawns still use tile coordinates.
    const float worldX = request.useWorldPosition
        ? request.worldX
        : static_cast<float>(request.gridX * tilemap.GetTileWidth());
    
    const float worldY = request.useWorldPosition
        ? request.worldY
        : static_cast<float>(request.gridY * tilemap.GetTileHeight());

    // ----------------------------------------------------------------------
    // 4. Retrieve metadata + JSON template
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

    // REQUIRED for animation auto-binding + sprite metadata
    loader.SetCurrentEntityDef(*def);

    // ----------------------------------------------------------------------
    // 5. Route to the appropriate factory
    // ----------------------------------------------------------------------
    if (def->category == "Monster")
    {
        MonsterFactory::CreateInto(entity, registry, components, loader, *def, *templateJson, level);
    }
    else if (def->category == "Player")
    {
        PlayerFactory::CreateInto(entity, registry, components, loader, *def, *templateJson, level);
    }
    else if (def->category == "Item")
    {
        loader.LoadInto(entity, *templateJson);
    }
    else if (def->category == "Static")
    {
        loader.LoadInto(entity, *templateJson);
    }
    else if (def->category == "Projectile")
    {
        const float spawnX = request.useWorldPosition
            ? request.worldX
            : static_cast<float>(request.gridX * tilemap.GetTileWidth());

        const float spawnY = request.useWorldPosition
            ? request.worldY
            : static_cast<float>(request.gridY * tilemap.GetTileHeight());

        ProjectileFactory::CreateInto(entity,
                                      registry,
                                      components,
                                      loader,
                                      *def,
                                      *templateJson,
                                      level,
                                      spawnX,
                                      spawnY,
                                      request.velocityX,
                                      request.velocityY);
    }
    else
    {
        Log::Error("spawn",
                   "Unsupported category '%s' for entity ID %d",
                   def->category.c_str(),
                   entityId);
        return;
    }

    // ----------------------------------------------------------------------
    // 6. Ensure TransformComponent exists
    // ----------------------------------------------------------------------
    if (def->category != "Projectile")
    {
        if (!components.Has<ECS::TransformComponent>(entity))
        {
            ECS::TransformComponent t{};
            t.x = worldX;
            t.y = worldY;
            components.Add(entity, t);
        }
        else
        {
            auto& transform = components.Get<ECS::TransformComponent>(entity);
            transform.x = worldX;
            transform.y = worldY;
        }
    }

    // ----------------------------------------------------------------------
    // 7. Apply optional pickup quantity override
    // ----------------------------------------------------------------------
    if (request.pickupQuantityOverride >= 0 &&
        components.Has<ECS::PickupComponent>(entity))
    {
        auto& pickup = components.Get<ECS::PickupComponent>(entity);
        pickup.quantity = request.pickupQuantityOverride;
    }

    Log::Info("spawn",
              "Spawned entity %d at (%d,%d) [P=%d, MMM=%d, XX=%d]",
              entityId,
              request.gridX, request.gridY,
              categoryP, familyMMM, level);
}

} // namespace Game
