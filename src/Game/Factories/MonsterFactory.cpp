/**
 * ============================================================================
 * @file MonsterFactory.cpp
 * @brief Configures monster entities using preloaded JSON templates.
 *
 * ARCHITECTURAL ROLE
 * ------------------
 * MonsterFactory is a data-driven configurator for monster entities.
 *
 * It does NOT:
 *   • Create entity IDs
 *   • Perform any file I/O
 *   • Resolve paths
 *   • Own or manage entity lifetimes
 *
 * It DOES:
 *   • Use EntityLoader to populate an existing entity from JSON
 *   • Apply sprite overrides (scale, pivot, feet offset)
 *   • Ensure required AI components exist
 *   • Ensure a CollisionComponent exists with sane defaults
 *   • Apply level-based stat scaling
 *   • Apply optional random prefix modifiers
 *
 * SpawnConductor:
 *   • Creates the entity ID
 *   • Decides when/where monsters spawn
 *
 * MonsterFactory:
 *   • Configures the monster entity
 * ============================================================================
 */

#include "Game/System/EntityDataEntry.h"
#include "MonsterFactory.h"

// ECS Components
#include "ECS/Components/AIMemoryComponent.h"
#include "ECS/Components/AIRangedComponent.h"
#include "ECS/Components/AIStateComponent.h"
#include "ECS/Components/AIBlockComponent.h"
#include "ECS/Components/AIJumpComponent.h"
#include "ECS/Components/AIDropDownComponent.h"
#include "ECS/Components/AIVisionComponent.h"
#include "ECS/Components/AITargetComponent.h"
#include "ECS/Components/AIPatrolComponent.h"
#include "ECS/Components/PlayerStateComponent.h"

#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/SpriteComponent.h"
#include "ECS/Components/HealthComponent.h"
#include "ECS/Components/CombatStatsComponent.h"
#include "ECS/Components/MovementModeComponent.h"
#include "ECS/Components/MovementStatsComponent.h"
#include "ECS/Components/EnemyTag.h"
#include "ECS/Components/CollisionComponent.h"

// Game World
#include "Game/World/EntityLoader.h"
#include "Game/World/Random.h"

// Engine
#include "Engine/Core/Logging/Log.h"

#include <algorithm>
#include <vector>

namespace Game
{
    // ========================================================================
    // INTERNAL HELPERS
    // ========================================================================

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

    // ========================================================================
    // PUBLIC API — CONFIGURE EXISTING ENTITY
    // ========================================================================

    void MonsterFactory::CreateInto(
        ECS::Entity e,
        ECS::EntityRegistry& registry,
        ECS::ComponentManager& components,
        Game::EntityLoader& loader,
        const EntityDataEntry& def,
        const nlohmann::json& templateJson,
        int level)
    {
        using namespace ECS;
        (void)registry; // reserved for future use

        loader.SetCurrentEntityDef(def);

        if (def.category != "Monster")
        {
            Log::Error("MonsterFactory",
                       "Entity ID %d is not a Monster (category = %s)",
                       def.id, def.category.c_str());
            return;
        }

        // ---------------------------------------------------------------------
        // 1. Populate the entity with JSON-defined components
        // ---------------------------------------------------------------------
        loader.LoadInto(e, templateJson);

        if (!components.Has<PlayerStateComponent>(e))
        {
            PlayerStateComponent state{};
            state.state = PlayerState::Idle;
            state.previousState = PlayerState::Idle;
            state.stateTimer = 0.0f;
            state.coyoteTimer = 0.0f;
            state.jumpBufferTimer = 0.0f;
            state.dashCooldown = 0.0f;
            state.attackCooldown = 0.0f;
            state.dashDuration = 0.15f;
            state.dashTimer = 0.0f;
            state.invulnTimer = 0.0f;
            components.Add<PlayerStateComponent>(e, state);
        }

        // ---------------------------------------------------------------------
        // 2. Apply sprite overrides
        // ---------------------------------------------------------------------
        ApplySpriteOverrides(components, e, loader.GetLastLoadedJSON());

        // ---------------------------------------------------------------------
        // 3. Ensure CollisionComponent exists (Goblin fix)
        // ---------------------------------------------------------------------
        if (!components.Has<CollisionComponent>(e))
        {
            CollisionComponent col{};
            col.width   = 36.0f;
            col.height  = 52.0f;
            col.offsetX = -18.0f;
            col.offsetY = 1.0f;
            col.isSolid = true;

            components.Add<CollisionComponent>(e, col);
        }

        // ---------------------------------------------------------------------
        // 4. Ensure AI components
        // ---------------------------------------------------------------------
        EnsureAIComponents(components, e);

        // ---------------------------------------------------------------------
        // 5. Apply level scaling
        // ---------------------------------------------------------------------
        ApplyLevelScaling(components, e, level);

        // ---------------------------------------------------------------------
        // 6. Apply random prefix modifiers
        // ---------------------------------------------------------------------
        ApplyRandomPrefix(components, e);

        Log::Info("MonsterFactory",
                  "Configured Monster entity %d (%s)",
                  def.id, def.name.c_str());
    }

    // ========================================================================
    // AI DEFAULTS
    // ========================================================================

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
            vision.radius = 250.0f;
            vision.loseSightTime = 1.0f;
            vision.loseSightTimer = 0.0f;
            c.Add<AIVisionComponent>(e, vision);
        }

        if (!c.Has<AIMemoryComponent>(e))
        {
            AIMemoryComponent memory{};
            memory.alerted = false;
            memory.lastKnownX = 0.0f;
            memory.lastKnownY = 0.0f;
            memory.timeSinceLastSeen = 0.0f;
            memory.maxMemoryTime = 1.5f;
            c.Add<AIMemoryComponent>(e, memory);
        }

        if (!c.Has<AITargetComponent>(e))
        {
            AITargetComponent tgt{};
            tgt.target = INVALID_ENTITY;
            c.Add<AITargetComponent>(e, tgt);
        }

        if (!c.Has<MovementModeComponent>(e))
        {
            MovementModeComponent mode{};
            mode.mode = MovementMode::Grounded;
            c.Add<MovementModeComponent>(e, mode);
        }

        if (!c.Has<AIRangedComponent>(e))
        {
            AIRangedComponent ranged{};
            ranged.canShoot = false;
            ranged.minRange = 80.0f;
            ranged.maxRange = 220.0f;
            ranged.fireCooldown = 1.25f;
            ranged.projectileType = "";
            ranged.cooldownTimer = 0.0f;
            c.Add<AIRangedComponent>(e, ranged);
        }

        if (!c.Has<AIJumpComponent>(e))
        {
            AIJumpComponent jump{};
            jump.canJump = false;
            jump.jumpCooldown = 0.95f;
            jump.minGapWidth = 24.0f;
            jump.maxGapWidth = 72.0f;
            jump.minJumpUpHeight = 16.0f;
            jump.maxJumpUpHeight = 112.0f;
            jump.minJumpDownHeight = 16.0f;
            jump.maxJumpDownHeight = 128.0f;
            jump.cooldownTimer = 0.0f;
            c.Add<AIJumpComponent>(e, jump);
        }

        if (c.Has<AIJumpComponent>(e) && c.Has<EnemyTag>(e))
        {
            auto& jump = c.Get<AIJumpComponent>(e);
            const auto& tag = c.Get<EnemyTag>(e);

            if (tag.baseType == "Skeleton" || tag.baseType == "Goblin")
            {
                jump.canJump = true;
            }
        }

        if (!c.Has<AIDropDownComponent>(e))
        {
            AIDropDownComponent drop{};
            drop.canDropDown = false;
            c.Add<AIDropDownComponent>(e, drop);
        }

        if (c.Has<AIDropDownComponent>(e) && c.Has<EnemyTag>(e))
        {
            auto& drop = c.Get<AIDropDownComponent>(e);
            const auto& tag = c.Get<EnemyTag>(e);

            if (tag.baseType == "Goblin" || tag.baseType == "Skeleton")
            {
                drop.canDropDown = true;
            }
        }

        if (!c.Has<AIBlockComponent>(e) &&
        c.Has<EnemyTag>(e))
        {
            const auto& tag = c.Get<EnemyTag>(e);

            if (tag.baseType == "Skeleton")
            {
                AIBlockComponent block{};
                block.canBlock = true;
                block.blockChance = 1.0f;
                block.blockCooldown = 1.45f;
                block.blockDuration = 0.40f;
                block.minReactionTime = 0.0f;

                block.blockWindup = 0.20f;
                block.blockRecovery = 0.40f;

                block.cooldownTimer = 0.0f;
                block.windupTimer = 0.0f;
                block.activeTimer = 0.0f;
                block.recoveryTimer = 0.0f;

                block.justStartedBlock = false;
                block.inWindup = false;
                block.inRecovery = false;

                block.shieldContactAdjusted = false;
                block.originalHurtboxOffsetX = 0.0f;
                block.originalHurtboxOffsetY = 0.0f;
                block.originalHurtboxWidth = 0.0f;
                block.originalHurtboxHeight = 0.0f;

                c.Add<AIBlockComponent>(e, block);
            }
        }
    }

    // ========================================================================
    // LEVEL SCALING
    // ========================================================================

    void MonsterFactory::ApplyLevelScaling(
        ECS::ComponentManager& components,
        ECS::Entity e,
        int level)
    {
        using namespace ECS;

        const int idx = std::clamp(level - 1, 0, 3);

        auto& health = components.Get<HealthComponent>(e);
        auto& combat = components.Get<CombatStatsComponent>(e);
        auto& move   = components.Get<MovementStatsComponent>(e);

        SpriteComponent* spritePtr =
            components.Has<SpriteComponent>(e)
            ? &components.Get<SpriteComponent>(e)
            : nullptr;

        static constexpr float SIZE_SCALE[4]  = { 0.75f, 1.00f, 1.25f, 1.50f };
        static constexpr float HP_SCALE[4]    = { 1.00f, 1.20f, 1.40f, 1.60f };
        static constexpr float DMG_SCALE[4]   = { 1.00f, 1.15f, 1.30f, 1.50f };
        static constexpr float SPEED_SCALE[4] = { 1.00f, 1.10f, 1.20f, 1.30f };

        const float randSize  = Random::Range(1.2f, 1.8f);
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

    // ========================================================================
    // RANDOM PREFIX MODIFIERS
    // ========================================================================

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
            "Frenzied", "Armored", "Swift", "Brutal", "Vicious"
        };

        const int index = Random::Int(0, static_cast<int>(PREFIXES.size()) - 1);
        const std::string& prefix = PREFIXES[index];

        auto& tag    = components.Get<EnemyTag>(e);
        auto& combat = components.Get<CombatStatsComponent>(e);
        auto& move   = components.Get<MovementStatsComponent>(e);

        tag.displayName = prefix + " " + tag.baseType;

        if (prefix == "Frenzied")
            combat.attackDamage = static_cast<int>(combat.attackDamage * 1.25f);
        else if (prefix == "Armored")
            combat.attackDamage = static_cast<int>(combat.attackDamage * 0.90f);
        else if (prefix == "Swift")
        {
            move.runSpeed  *= 1.30f;
            move.walkSpeed *= 1.20f;
        }
        else if (prefix == "Brutal")
            combat.attackDamage = static_cast<int>(combat.attackDamage * 1.35f);
        else if (prefix == "Vicious")
            combat.attackDamage = static_cast<int>(combat.attackDamage * 1.15f);
    }

} // namespace Game
