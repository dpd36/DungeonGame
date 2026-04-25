/**
 * ============================================================================
 * @file PlayerFactory.cpp
 * @brief Configures player entities using preloaded metadata + JSON templates.
 *
 * ARCHITECTURAL ROLE
 * ------------------
 * PlayerFactory is a *data-driven configurator* for player entities.
 *
 * It does NOT:
 *   • Create entity IDs
 *   • Perform file I/O
 *   • Load textures or animations
 *   • Decide spawn positions
 *   • Implement gameplay logic (input, combat, inventory, etc.)
 *
 * It DOES:
 *   • Use EntityLoader to populate an existing entity from JSON
 *   • Ensure PlayerTag exists
 *   • Provide a clean extension point for future player-specific components
 *
 * SpawnConductor is responsible for:
 *   • Creating the entity ID
 *   • Placing the player into world space
 *   • Integrating the player into the active ECS world
 *
 * PlayerFactory focuses solely on configuring the player entity.
 * ============================================================================
 */

#include "PlayerFactory.h"
#include "Game/World/EntityLoader.h"
#include "Game/System/EntityDataEntry.h"

#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/PlayerTag.h"
#include "ECS/Components/LightSourceComponent.h"

#include "Engine/Core/Logging/Log.h"

namespace Game
{

void PlayerFactory::CreateInto(ECS::Entity e,
                               ECS::EntityRegistry& registry,
                               ECS::ComponentManager& components,
                               Game::EntityLoader& loader,
                               const EntityDataEntry& def,
                               const nlohmann::json& json,
                               int level)
{
    (void)registry; // reserved for future use
    (void)level;    // player level scaling not implemented yet

    // -------------------------------------------------------------------------
    // REQUIRED: Set current entity definition so EntityLoader knows the ID
    // -------------------------------------------------------------------------
    loader.SetCurrentEntityDef(def);

    // -------------------------------------------------------------------------
    // 1. Populate the entity from JSON (NO file I/O here)
    // -------------------------------------------------------------------------
    loader.LoadInto(e, json);

    // -------------------------------------------------------------------------
    // 2. Ensure PlayerTag exists (JSON may already include it)
    // -------------------------------------------------------------------------
    if (!components.Has<ECS::PlayerTag>(e))
    {
        ECS::PlayerTag tag{};
        tag.playerIndex = 0;
        tag.isLocal = true;

        components.Add<ECS::PlayerTag>(e, tag);
    }

    // -------------------------------------------------------------------------
    // 3. Ensure player emits a basic torch light
    // -------------------------------------------------------------------------
    if (!components.Has<ECS::LightSourceComponent>(e))
    {
        ECS::LightSourceComponent light{};
        light.radiusTiles = 6.0f;
        light.intensity = 1.0f;
        light.falloff = 1.0f;
        light.enabled = true;
        light.dynamic = true;

        components.Add<ECS::LightSourceComponent>(e, light);
    }

    // -------------------------------------------------------------------------
    // 4. Future: add player-specific components
    // -------------------------------------------------------------------------
    // components.Add<PlayerStats>(e, ...);
    // components.Add<InventoryComponent>(e, ...);
    // components.Add<InputController>(e, ...);

    Log::Info("PlayerFactory",
              "Configured Player entity %d (%s)",
              def.id, def.name.c_str());
}

} // namespace Game
