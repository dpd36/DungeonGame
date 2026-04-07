/**
 * ============================================================================
 * @file MonsterFactory.cpp
 * @brief Implementation of MonsterFactory using preloaded JSON templates.
 *
 * OVERVIEW
 * --------
 * MonsterFactory is fully data‑driven and performs ZERO file I/O.
 *
 * SystemLoader is the ONLY subsystem permitted to load files. It preloads:
 *   • EntityDataIndex.json (project‑relative paths resolved to absolute)
 *   • All monster JSON templates (entityConfig)
 *
 * MonsterFactory receives:
 *   • const EntityDataEntry&     (metadata with absolute paths already resolved)
 *   • const nlohmann::json&      (preloaded template JSON)
 *
 * MonsterFactory NEVER:
 *   • Reads files
 *   • Writes files
 *   • Resolves paths
 *   • Calls GetProjectPath()
 *   • Performs any I/O
 *
 * It only:
 *   • Constructs ECS entities via EntityLoader
 *   • Applies sprite overrides
 *   • Ensures required AI components exist
 *   • Applies level‑based stat scaling
 *   • Applies optional random prefixes
 * ============================================================================
 */

// Game System
#include "Game/System/EntityDataEntry.h"
#include "Game/Factories/MonsterFactory.h"

// ECS Components
#include "ECS/Components/AIStateComponent.h"
#include "ECS/Components/AIVisionComponent.h"
#include "ECS/Components/AITargetComponent.h"
#include "ECS/Components/AIPatrolComponent.h"

#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/SpriteComponent.h"
#include "ECS/Components/HealthComponent.h"
#include "ECS/Components/CombatStatsComponent.h"
#include "ECS/Components/MovementStatsComponent.h"
#include "ECS/Components/EnemyTag.h"

// Game World
#include "Game/World/EntityLoader.h"
#include "Game/World/Random.h"

// Engine
#include "Engine/Core/Logging/Log.h"

#include <algorithm>
#include <vector>
#include <typeinfo>
#include <iostream>

struct _MF_DEBUG_PRINT {
    _MF_DEBUG_PRINT() {
        std::cout << "HEADER SIGNATURE:\n"
                  << typeid(decltype(&Game::MonsterFactory::Create)).name()
                  << "\n\nCPP SIGNATURE:\n"
                  << typeid(&Game::MonsterFactory::Create).name()
                  << std::endl;
    }
} _mf_debug_print;

namespace Game
{
    // ============================================================================
    // INTERNAL HELPERS
    // ============================================================================

    void MonsterFactory::ApplySpriteOverrides(
        ECS::ComponentManager& components,
        ECS::Entity e,
        const nlohmann::json& json)
    {
        using namespace ECS;

        if (!json.contains("Sprite"))
            return;

        if (!components.Has<SpriteComponent>(e))
            return;

        const auto& s = json["Sprite"];
        auto& sprite = components.Get<SpriteComponent>(e);

        if (s.contains("scaleX")) sprite.scaleX = s["scaleX"];
        if (s.contains("scaleY")) sprite.scaleY = s["scaleY"];
        if (s.contains("rotation")) sprite.rotation = s["rotation"];

        if (s.contains("pivotX")) sprite.pivotX = s["pivotX"];
        if (s.contains("pivotY")) sprite.pivotY = s["pivotY"];

        if (s.contains("feetOffsetFromBottom"))
            sprite.feetOffsetFromBottom = s["feetOffsetFromBottom"];
    }

    // ============================================================================
    // PUBLIC API — DATA‑DRIVEN ENTRY POINT
    // ============================================================================

    ECS::Entity MonsterFactory::Create(
        ECS::EntityRegistry& registry,
        ECS::ComponentManager& components,
        Game::EntityLoader& loader,
        const EntityDataEntry& def,
        const nlohmann::json& templateJson,
        int level)
    {
        // -------------------------------------------------------------------------
        // REQUIRED: Set current entity definition so EntityLoader knows the ID
        // -------------------------------------------------------------------------
        loader.SetCurrentEntityDef(def);

        // -------------------------------------------------------------------------
        // 1. Validate category
        // -------------------------------------------------------------------------
        if (def.category != "Monster")
        {
            Log::Error("MonsterFactory",
                       "Entity ID %d is not a Monster (category = %s)",
                       def.id, def.category.c_str());
            return ECS::Entity(ECS::INVALID_ENTITY);
        }

        // -------------------------------------------------------------------------
        // 2. Construct base entity (NO file I/O)
        // -------------------------------------------------------------------------
        ECS::Entity monster = loader.LoadFromJson(templateJson);

        // -------------------------------------------------------------------------
        // 3. Apply sprite overrides
        // -------------------------------------------------------------------------
        ApplySpriteOverrides(components, monster, loader.GetLastLoadedJSON());

        // -------------------------------------------------------------------------
        // 4. Ensure AI components
        // -------------------------------------------------------------------------
        EnsureAIComponents(components, monster);

        // -------------------------------------------------------------------------
        // 5. Apply level scaling
        // -------------------------------------------------------------------------
        ApplyLevelScaling(components, monster, level);

        // -------------------------------------------------------------------------
        // 6. Apply random prefix modifiers
        // -------------------------------------------------------------------------
        ApplyRandomPrefix(components, monster);

        return monster;
    }

    // ============================================================================
    // AI DEFAULTS
    // ============================================================================

    void MonsterFactory::EnsureAIComponents(ECS::ComponentManager& c, ECS::Entity e)
    {
        using namespace ECS;

        if (!c.Has<AIStateComponent>(e))
        {
            AIStateComponent ai{};
            ai.state = AIState::Idle;
            ai.stateTimer = 0.0f;
            c.Add<AIStateComponent>(e, ai);
        }

        if (!c.Has<AIVisionComponent>(e))
        {
            AIVisionComponent vision{};
            vision.radius = 200.0f;
            vision.loseSightTime = 1.0f;
            vision.loseSightTimer = 0.0f;
            c.Add<AIVisionComponent>(e, vision);
        }

        if (!c.Has<AITargetComponent>(e))
        {
            AITargetComponent tgt{};
            tgt.target = INVALID_ENTITY;
            c.Add<AITargetComponent>(e, tgt);
        }

        // AIPatrolComponent is optional
    }

    // ============================================================================
    // LEVEL SCALING
    // ============================================================================

    void MonsterFactory::ApplyLevelScaling(
        ECS::ComponentManager& components,
        ECS::Entity e,
        int level)
    {
        using namespace ECS;

        const int idx = std::clamp(level - 1, 0, 3);

        auto& health    = components.Get<HealthComponent>(e);
        auto& combat    = components.Get<CombatStatsComponent>(e);
        auto& move      = components.Get<MovementStatsComponent>(e);

        SpriteComponent* spritePtr =
            components.Has<SpriteComponent>(e)
            ? &components.Get<SpriteComponent>(e)
            : nullptr;

        static constexpr float SIZE_SCALE[4]  = { 0.75f, 1.00f, 1.25f, 1.50f };
        static constexpr float HP_SCALE[4]    = { 1.00f, 1.20f, 1.40f, 1.60f };
        static constexpr float DMG_SCALE[4]   = { 1.00f, 1.15f, 1.30f, 1.50f };
        static constexpr float SPEED_SCALE[4] = { 1.00f, 1.10f, 1.20f, 1.30f };

        const float randSize  = Random::Range(0.9f, 1.1f);
        const float randHP    = Random::Range(0.9f, 1.1f);
        const float randDmg   = Random::Range(0.9f, 1.1f);
        const float randSpeed = Random::Range(0.9f, 1.1f);

        if (spritePtr)
        {
            spritePtr->scaleX *= SIZE_SCALE[idx] * randSize;
            spritePtr->scaleY *= SIZE_SCALE[idx] * randSize;
        }

        int newMaxHP = static_cast<int>(health.maxHP * HP_SCALE[idx] * randHP);
        health.maxHP = std::max(1, newMaxHP);
        health.current = health.maxHP;

        int newDamage = static_cast<int>(combat.attackDamage * DMG_SCALE[idx] * randDmg);
        combat.attackDamage = std::max(1, newDamage);

        move.walkSpeed *= SPEED_SCALE[idx] * randSpeed;
        move.runSpeed  *= SPEED_SCALE[idx] * randSpeed;
    }

    // ============================================================================
    // RANDOM PREFIX MODIFIERS
    // ============================================================================

    void MonsterFactory::ApplyRandomPrefix(
        ECS::ComponentManager& components,
        ECS::Entity e)
    {
        using namespace ECS;

        if (!components.Has<EnemyTag>(e))
            return;

        if (!Random::Bool(0.25f))
            return;

        static const std::vector<std::string> PREFIXES = {
            "Frenzied",
            "Armored",
            "Swift",
            "Brutal",
            "Vicious"
        };

        const int index = Random::Int(0, static_cast<int>(PREFIXES.size()) - 1);
        const std::string& prefix = PREFIXES[index];

        auto& tag    = components.Get<EnemyTag>(e);
        auto& combat = components.Get<CombatStatsComponent>(e);
        auto& move   = components.Get<MovementStatsComponent>(e);

        tag.displayName = prefix + " " + tag.baseType;

        if (prefix == "Frenzied")
        {
            combat.attackDamage = static_cast<int>(combat.attackDamage * 1.25f);
        }
        else if (prefix == "Armored")
        {
            combat.attackDamage = static_cast<int>(combat.attackDamage * 0.90f);
        }
        else if (prefix == "Swift")
        {
            move.runSpeed  *= 1.30f;
            move.walkSpeed *= 1.20f;
        }
        else if (prefix == "Brutal")
        {
            combat.attackDamage = static_cast<int>(combat.attackDamage * 1.35f);
        }
        else if (prefix == "Vicious")
        {
            combat.attackDamage = static_cast<int>(combat.attackDamage * 1.15f);
        }
    }

} // namespace Game
