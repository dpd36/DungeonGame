#pragma once

/**
 * ============================================================================
 * @file SpawnConductor.h
 * @brief Central coordinator for converting SpawnRequest → ECS entities.
 *
 * ROLE
 * ----
 * SpawnConductor is the routing layer of the unified spawn pipeline.
 * It does NOT:
 *   • load files
 *   • parse JSON
 *   • perform category-specific construction
 *
 * It DOES:
 *   • decode PMMMXX (P = category, MMM = family, XX = level)
 *   • retrieve metadata + templates from SystemLoader (already in memory)
 *   • route to the correct factory (Player / Monster / Item / future)
 *   • place the entity in world space using tile coordinates
 *
 * SpawnConductor is the ONLY place where category routing occurs.
 * ============================================================================
 */

#include "Game/World/SpawnRequest.h"
#include "Game/World/Tilemap.h"

namespace ECS
{
    class EntityRegistry;
    class ComponentManager;
}

namespace Game
{
    class EntityLoader;
    struct EntityDataEntry;     // metadata only (no JSON)
    class SystemLoader;         // provides metadata + templates

    class SpawnConductor
    {
    public:
        /**
         * @brief Convert a SpawnRequest (PMMMXX) into an ECS entity.
         *
         * Requirements:
         *   • ECS::EntityRegistry  – entity allocation + storage
         *   • ECS::ComponentManager – component construction
         *   • Game::EntityLoader   – JSON → ECS construction
         *   • Game::SystemLoader   – metadata + JSON templates (no I/O)
         *   • Game::Tilemap        – tile → world coordinate conversion
         *
         * No file I/O occurs here.
         * All data must already be loaded by SystemLoader.
         */
        static void Execute(const SpawnRequest& request,
                            ECS::EntityRegistry& registry,
                            ECS::ComponentManager& components,
                            EntityLoader& loader,
                            const SystemLoader& systemLoader,
                            const Tilemap& tilemap);
    };
} // namespace Game
