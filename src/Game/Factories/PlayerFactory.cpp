#include "Game/Factories/PlayerFactory.h"
#include "Game/World/EntityLoader.h"
#include "Game/System/EntityDataEntry.h"
#include "ECS/Components/PlayerTag.h"

#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/PlayerTag.h"
#include "Engine/Core/Logging/Log.h"

namespace Game
{

ECS::Entity PlayerFactory::Create(ECS::EntityRegistry& registry,
                                  ECS::ComponentManager& components,
                                  Game::EntityLoader& loader,
                                  const EntityDataEntry& def,
                                  const nlohmann::json& json,
                                  int level)
{
    // -------------------------------------------------------------------------
    // REQUIRED: Set current entity definition so EntityLoader knows the ID
    // -------------------------------------------------------------------------
    loader.SetCurrentEntityDef(def);

    // -------------------------------------------------------------------------
    // 1. Base construction from JSON
    // -------------------------------------------------------------------------
    ECS::Entity e = loader.LoadFromJson(json);
    if (!e.IsValid())
    {
        Log::Error("PlayerFactory", "Failed to construct player entity %d", def.id);
        return ECS::Entity{}; // invalid
    }

    // -------------------------------------------------------------------------
    // 2. Ensure PlayerTag exists (JSON may already include it)
    // -------------------------------------------------------------------------
    if (!components.Has<ECS::PlayerTag>(e))
    {
        components.Add<ECS::PlayerTag>(e, ECS::PlayerTag{/*playerIndex=*/0, /*isLocal=*/true});
    }

    // -------------------------------------------------------------------------
    // 3. Future: add player-specific components
    // -------------------------------------------------------------------------
    // components.Add<PlayerStats>(e, ...);
    // components.Add<InventoryComponent>(e, ...);
    // components.Add<InputController>(e, ...);

    Log::Info("PlayerFactory", "Constructed Player entity %d (%s)",
              def.id, def.name.c_str());

    return e;
}

} // namespace Game
