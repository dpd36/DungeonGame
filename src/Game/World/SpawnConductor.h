#pragma once

/**
 * ============================================================================
 * @file SpawnConductor.h
 * @brief Central coordinator for converting SpawnRequest → ECS entities.
 *
 * ARCHITECTURAL ROLE
 * ------------------
 * SpawnConductor is the *activation layer* of the entity pipeline.
 *
 * It does NOT:
 *   • load files
 *   • parse JSON
 *   • construct components
 *   • perform category-specific logic internally
 *
 * It DOES:
 *   • decode PMMMXX (P = category, MMM = family, XX = level)
 *   • retrieve metadata + templates from SystemLoader (already in memory)
 *   • route construction to the correct factory (Player / Monster / Item / future)
 *   • CREATE the entity ID via EntityRegistry::Create()
 *   • pass the entity ID into the factory for configuration
 *   • place the entity in world space using tile coordinates
 *
 * ENTITY LIFECYCLE (high-level)
 * -----------------------------
 * 1) SystemLoader loads metadata + JSON templates at startup.
 * 2) SpawnConductor receives a SpawnRequest.
 * 3) SpawnConductor allocates the ECS entity ID (registry.Create()).
 * 4) SpawnConductor calls the appropriate factory to *configure* the entity.
 * 5) SpawnConductor places the entity into world space.
 * 6) ECS systems (Animation, Collision, Physics, AI) begin updating the entity.
 *
 * SpawnConductor is the ONLY place where category routing and world activation occur.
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
         * @brief Convert a SpawnRequest (PMMMXX) into a fully activated ECS entity.
         *
         * Responsibilities:
         *   • Decode PMMMXX (category, family, level)
         *   • Retrieve metadata + JSON templates from SystemLoader
         *   • Route construction to the correct factory
         *   • Allocate the entity ID (EntityRegistry::Create)
         *   • Pass the entity ID into the factory for configuration
         *   • Place the entity in world space (tile → world conversion)
         *
         * Requirements:
         *   • ECS::EntityRegistry   – entity allocation + liveness tracking
         *   • ECS::ComponentManager – component storage + lookup
         *   • Game::EntityLoader    – JSON → ECS component population
         *   • Game::SystemLoader    – metadata + JSON templates (no I/O)
         *   • Game::Tilemap         – tile → world coordinate conversion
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
