/**
 * ============================================================================
 * @file EntityLoader.cpp
 * @brief Pure data‑driven ECS entity constructor (NO world integration).
 *
 * ARCHITECTURAL ROLE
 * ------------------
 * EntityLoader is responsible ONLY for:
 *   • Creating a new ECS entity ID (registry.Create())
 *   • Attaching components from preloaded JSON templates
 *   • Binding animations using SpriteSheetCache
 *   • Storing the last-loaded JSON for factory overrides
 *   • Storing the current EntityDataEntry for animation auto-binding
 *
 * EntityLoader performs ZERO:
 *   • File I/O
 *   • Path resolution
 *   • Texture loading
 *   • World placement
 *   • AI logic
 *   • Collision logic
 *   • Spawn logic
 *
 * SystemLoader loads all JSON + sprite metadata.
 * SpawnConductor decides when/where entities enter the world.
 * MonsterFactory / PlayerFactory configure the entity after construction.
 *
 * EntityLoader simply constructs the entity.
 * ============================================================================
 */

#include "EntityLoader.h"
#include "Engine/Core/Logging/Log.h"
#include "Engine/Rendering/SpriteSheetCache.h"
#include "Game/System/SystemLoader/LoadEntityDataIndex.h"
#include "Game/System/SystemLoader/LoadSpriteData.h"

// Core ECS Components
#include "ECS/Components/TransformComponent.h"
#include "ECS/Components/PhysicsComponent.h"
#include "ECS/Components/InputComponent.h"
#include "ECS/Components/CollisionComponent.h"
#include "ECS/Components/CombatStatsComponent.h"
#include "ECS/Components/HealthComponent.h"
#include "ECS/Components/HitboxComponent.h"
#include "ECS/Components/HurtboxComponent.h"
#include "ECS/Components/SpriteComponent.h"
#include "ECS/Components/PlayerTag.h"
#include "ECS/Components/EnemyTag.h"
#include "ECS/Components/BossTagComponent.h"
#include "ECS/Components/FacingComponent.h"
#include "ECS/Components/PlayerStateComponent.h"
#include "ECS/Components/MovementStatsComponent.h"
#include "ECS/Components/CorpseComponent.h"
#include "ECS/Components/SoundComponent.h"
#include "ECS/Components/InventoryComponent.h"
#include "ECS/Components/PickupComponent.h"
#include "ECS/Components/ChestComponent.h"

// AI Components
#include "ECS/Components/AIStateComponent.h"
#include "ECS/Components/AIPatrolComponent.h"
#include "ECS/Components/AITargetComponent.h"
#include "ECS/Components/AIVisionComponent.h"
#include "ECS/Components/AIMemoryComponent.h"
#include "ECS/Components/AIBlockComponent.h"
#include "ECS/Components/AIRangedComponent.h"
#include "ECS/Components/AIJumpComponent.h"
#include "ECS/Components/MovementModeComponent.h"
#include "ECS/Components/LightSourceComponent.h"

namespace Game
{
    using json = nlohmann::json;

    // ============================================================================
    // CONSTRUCTOR
    // ============================================================================
    EntityLoader::EntityLoader(ECS::EntityRegistry& registry,
                               ECS::ComponentManager& components,
                               TextureManager& textureManager)
        : m_registry(registry)
        , m_components(components)
        , m_textureManager(textureManager)
        , m_currentEntityDef()
    {
    }

    // ============================================================================
    // LOAD ENTITY FROM PARSED JSON
    // ============================================================================
    /**
     * @brief Construct a new ECS entity from a pre-parsed JSON template.
     *
     * This function:
     *   • Creates a new ECS entity ID via registry.Create()
     *   • Attaches all components defined in the JSON
     *   • Auto-binds animations using SpriteSheetCache
     *
     * This function does NOT:
     *   • Place the entity in the world
     *   • Register the entity with systems
     *   • Perform any file I/O
     *   • Resolve paths
     *
     * SpawnConductor is responsible for world placement.
     */
    void EntityLoader::LoadInto(ECS::Entity e, const json& root)
    {
        m_lastJSON = root;

        const json& comps = root["components"];

        if (comps.contains("Transform"))      LoadTransform(e, comps["Transform"]);
        if (comps.contains("Physics"))        LoadPhysics(e, comps["Physics"]);
        if (comps.contains("Input"))          LoadInput(e, comps["Input"]);
        if (comps.contains("PlayerState"))    LoadPlayerState(e, comps["PlayerState"]);
        if (comps.contains("Facing"))         LoadFacing(e, comps["Facing"]);
        if (comps.contains("Collision"))      LoadCollision(e, comps["Collision"]);
        if (comps.contains("Hurtbox"))        LoadHurtbox(e, comps["Hurtbox"]);
        if (comps.contains("Hitbox"))         LoadHitbox(e, comps["Hitbox"]);
        if (comps.contains("Health"))         LoadHealth(e, comps["Health"]);
        if (comps.contains("CombatStats"))    LoadCombatStats(e, comps["CombatStats"]);
        if (comps.contains("MovementStats"))  LoadMovementStats(e, comps["MovementStats"]);
        if (comps.contains("Inventory"))      LoadInventory(e, comps["Inventory"]);
        if (comps.contains("Pickup"))         LoadPickup(e, comps["Pickup"]);
        if (comps.contains("Corpse"))         LoadCorpseComponent(e, comps["Corpse"]);

        if (comps.contains("Sprite"))
            LoadSprite(e, comps["Sprite"]);

        if (comps.contains("PlayerTag"))
        LoadPlayerTag(e, comps["PlayerTag"]);
        
        if (comps.contains("EnemyTag"))
            LoadEnemyTag(e, comps["EnemyTag"]);

        if (comps.contains("BossTag"))
            LoadBossTag(e, comps["BossTag"]);
        
        if (comps.contains("AIState"))       LoadAIState(e, comps["AIState"]);
        if (comps.contains("AIPatrol"))      LoadAIPatrol(e, comps["AIPatrol"]);
        if (comps.contains("AITarget"))      LoadAITarget(e, comps["AITarget"]);
        if (comps.contains("AIVision"))      LoadAIVision(e, comps["AIVision"]);
        if (comps.contains("AIMemory"))      LoadAIMemory(e, comps["AIMemory"]);
        if (comps.contains("AIBlock"))       LoadAIBlock(e, comps["AIBlock"]);
        if (comps.contains("AIRanged"))      LoadAIRanged(e, comps["AIRanged"]);
        if (comps.contains("AIJump"))        LoadAIJump(e, comps["AIJump"]);
        if (comps.contains("MovementMode"))  LoadMovementMode(e, comps["MovementMode"]);
        if (comps.contains("LightSource"))   LoadLightSource(e, comps["LightSource"]);
        if (comps.contains("Sound")) LoadSound(e, comps["Sound"]);
    if (comps.contains("Chest"))        LoadChestComponent(e, comps["Chest"]);

        // ============================================================================
        // FINALIZE FEET OFFSET (Sprite + Physics must both exist)
        // ============================================================================
        if (m_components.Has<ECS::SpriteComponent>(e) &&
            m_components.Has<ECS::PhysicsComponent>(e))
        {
            auto& sprite = m_components.Get<ECS::SpriteComponent>(e);
            auto& phys   = m_components.Get<ECS::PhysicsComponent>(e);

            if (sprite.sheet)
            {
                const float spriteWidth =
                    sprite.sheet->frameWidth * sprite.scaleX;

                phys.feetOffsetX =
                    (sprite.pivotX - 0.5f) * spriteWidth;
            }
        }
    }

    // ============================================================================
    // COMPONENT LOADERS
    // ============================================================================
    void EntityLoader::LoadPlayerTag(ECS::Entity e, const json& j)
    {
        ECS::PlayerTag c;
        c.playerIndex = j.value("playerIndex", 0);
        c.isLocal     = j.value("isLocal", true);
        m_components.Add(e, c);
    }

    void EntityLoader::LoadSound(ECS::Entity e, const json& j)
    {
        ECS::SoundComponent c;
        c.onHit     = j.value("onHit",     0);
        c.onDeath   = j.value("onDeath",   0);
        c.onSpawn   = j.value("onSpawn",   0);
        c.onPickup  = j.value("onPickup",  0);
        c.footstep  = j.value("footstep",  0);
        m_components.Add(e, c);
    }

    void EntityLoader::LoadEnemyTag(ECS::Entity e, const json& j)
    {
        ECS::EnemyTag c;
        c.baseType    = j.value("baseType", "");
        c.displayName = j.value("displayName", c.baseType);
        m_components.Add(e, c);
    }

    void EntityLoader::LoadBossTag(ECS::Entity e, const json& j)
    {
        ECS::BossTagComponent c;

        c.displayName   = j.value("displayName", std::string("Boss"));
        c.showHealthBar = j.value("showHealthBar", true);
        c.barWidth      = j.value("barWidth", 120.0f);
        c.barHeight     = j.value("barHeight", 8.0f);
        c.offsetY       = j.value("offsetY", -24.0f);
        
        m_components.Add(e, c);
    }

    void EntityLoader::LoadTransform(ECS::Entity e, const json& j)
    {
        ECS::TransformComponent c;
        c.x = j.value("x", 0.0f);
        c.y = j.value("y", 0.0f);
        m_components.Add(e, c);
    }

    void EntityLoader::LoadPhysics(ECS::Entity e, const json& j)
    {
        ECS::PhysicsComponent c;
        c.vx             = j.value("vx", 0.0f);
        c.vy             = j.value("vy", 0.0f);
        c.ax             = j.value("ax", 0.0f);
        c.ay             = j.value("ay", 0.0f);
        c.mass           = j.value("mass", 1.0f);
        c.friction       = j.value("friction", 0.4f);
        c.gravityEnabled = j.value("gravityEnabled", true);
        c.gravityScale   = j.value("gravityScale", 100.0f);
        c.damping        = j.value("damping", 0.15f);
        m_components.Add(e, c);
    }

    void EntityLoader::LoadInput(ECS::Entity e, const json&)
    {
        ECS::InputComponent c;
        m_components.Add(e, c);
    }

    void EntityLoader::LoadPlayerState(ECS::Entity e, const json&)
    {
        ECS::PlayerStateComponent c;
        c.state           = ECS::PlayerState::Idle;
        c.previousState   = ECS::PlayerState::Idle;
        c.stateTimer      = 0.0f;
        c.coyoteTimer     = 0.0f;
        c.jumpBufferTimer = 0.0f;
        c.dashCooldown    = 0.0f;
        c.attackCooldown  = 0.0f;
        c.invulnTimer     = 0.0f;
        m_components.Add(e, c);
    }

    void EntityLoader::LoadFacing(ECS::Entity e, const json&)
    {
        ECS::FacingComponent c;
        c.dir                  = Direction::South;
        c.previousDir          = Direction::South;
        c.justChangedDirection = false;
        c.turnTimer            = 0.0f;
        m_components.Add(e, c);
    }

    void EntityLoader::LoadCollision(ECS::Entity e, const json& j)
    {
        ECS::CollisionComponent c;
        c.width   = j.value("width", 40.0f);
        c.height  = j.value("height", 80.0f);
        c.isSolid = j.value("isSolid", true);
        c.offsetX = j.value("offsetX", 0.0f);
        c.offsetY = j.value("offsetY", -8.0f);
        m_components.Add(e, c);
    }

    void EntityLoader::LoadHurtbox(ECS::Entity e, const json& j)
    {
        ECS::HurtboxComponent c;
        c.width             = j.value("width", 40.0f);
        c.height            = j.value("height", 80.0f);
        c.offsetX           = j.value("offsetX", 0.0f);
        c.offsetY           = j.value("offsetY", -8.0f);
        c.active            = j.value("active", true);
        c.team              = j.value("team", 0);
        c.disableTimer      = 0.0f;
        c.damageMultiplier  = j.value("damageMultiplier", 1.0f);
        c.staggerResistance = j.value("staggerResistance", 0.0f);
        m_components.Add(e, c);
    }

    void EntityLoader::LoadHitbox(ECS::Entity e, const json& j)
    {
        ECS::HitboxComponent c;
        c.width             = j.value("width", 50.0f);
        c.height            = j.value("height", 40.0f);
        c.offsetX           = j.value("offsetX", 20.0f);
        c.offsetY           = j.value("offsetY", -40.0f);
    
        c.damage            = j.value("damage", 0);
    
        c.active            = j.value("active", false);
        c.team              = j.value("team", 0);
    
        c.knockbackX        = j.value("knockbackX", 1.0f);
        c.knockbackY        = j.value("knockbackY", 0.0f);
        c.knockbackStrength = j.value("knockbackStrength", 250.0f);
    
        c.lifetime          = j.value("lifetime", 0.0f);
        c.hitCooldown       = j.value("hitCooldown", 0.0f);
        c.singleHit         = j.value("singleHit", true);
    
        c.activeStartFrame  = j.value("activeStartFrame", -1);
        c.activeEndFrame    = j.value("activeEndFrame", -1);
        c.hitstopOnHit      = j.value("hitstopOnHit", 0.0f);
    
        m_components.Add(e, c);
    }

    void EntityLoader::LoadHealth(ECS::Entity e, const json& j)
    {
        ECS::HealthComponent c;
        c.current = j.value("current", 100);
        c.maxHP   = j.value("maxHP", 100);
        c.alive   = true;
        m_components.Add(e, c);
    }

    void EntityLoader::LoadCombatStats(ECS::Entity e, const json& j)
    {
        ECS::CombatStatsComponent c;
        c.attackDamage       = j.value("attackDamage", 10);
        c.invincibilityTimer = 0.0f;
        c.hurtCooldown       = 0.0f;
        m_components.Add(e, c);
    }

    void EntityLoader::LoadMovementStats(ECS::Entity e, const json& j)
    {
        ECS::MovementStatsComponent c;
        c.walkSpeed      = j.value("walkSpeed", 180.0f);
        c.runSpeed       = j.value("runSpeed", 380.0f);
        c.acceleration   = j.value("acceleration", 1000.0f);
        c.deceleration   = j.value("deceleration", c.acceleration * 1.5f);
        c.airControl     = j.value("airControl", 0.65f);
        c.jumpImpulse    = j.value("jumpImpulse", 400.0f);
        c.coyoteTime     = j.value("coyoteTime", 0.10f);
        c.jumpBufferTime = j.value("jumpBufferTime", 0.20f);
        c.dashSpeed      = j.value("dashSpeed", 600.0f);
        c.dashDuration   = j.value("dashDuration", 0.3f);
        m_components.Add(e, c);
    }

    void EntityLoader::LoadInventory(ECS::Entity e, const json& j)
    {
        ECS::InventoryComponent c;

        c.gold = j.value("gold", 0);
        c.lesserHealingPotions  = j.value("lesserHealingPotions", 0);
        c.healingPotions        = j.value("healingPotions", 0);
        c.greaterHealingPotions = j.value("greaterHealingPotions", 0);

        m_components.Add(e, c);
    }

    void EntityLoader::LoadPickup(ECS::Entity e, const json& j)
    {
        ECS::PickupComponent c;

        const std::string type = j.value("type", "Gold");

        if (type == "LesserHealingPotion")
            c.type = ECS::PickupType::LesserHealingPotion;
        else if (type == "HealingPotion")
            c.type = ECS::PickupType::HealingPotion;
        else if (type == "GreaterHealingPotion")
            c.type = ECS::PickupType::GreaterHealingPotion;
        else
            c.type = ECS::PickupType::Gold;

        c.quantity = j.value("quantity", 1);

        m_components.Add(e, c);
    }

    // ============================================================================
    // SPRITE LOADER (NO PATHS, NO FILE I/O)
    // ============================================================================
    void EntityLoader::LoadSprite(ECS::Entity e, const json& jSprite)
    {
        ECS::SpriteComponent c;

        // 1. Explicit animations
        bool hasExplicitAnimations =
            jSprite.contains("animations") &&
            jSprite["animations"].is_object();

        if (hasExplicitAnimations)
        {
            for (auto it = jSprite["animations"].begin();
                 it != jSprite["animations"].end();
                 ++it)
            {
                const std::string animName  = it.key();
                const std::string sheetName = it.value().get<std::string>();

                const Game::SpriteSheet* sheet =
                    Game::SpriteSheetCache::Get(sheetName);

                if (!sheet)
                {
                    Log::Error("EntityLoader",
                               "SpriteSheet '%s' not found in cache for animation '%s'",
                               sheetName.c_str(), animName.c_str());
                    continue;
                }

                c.animations[animName] = *sheet;
            }
        }

        // 2. Auto-bind animations
        if (!hasExplicitAnimations)
        {
            const int entityID = m_currentEntityDef.id;
            const auto& sheetMap = Game::GetSheetsForEntity(entityID);

            for (const auto& [animName, sheetName] : sheetMap)
            {
                const SpriteSheet* sheet = SpriteSheetCache::Get(sheetName);
                if (sheet)
                    c.animations[animName] = *sheet;
            }

            Log::Info("EntityLoader",
                      "Auto-bound %zu animations for entity %u",
                      c.animations.size(), (unsigned)e.id);
        }

        // 3. Default animation
        if (jSprite.contains("defaultAnimation") &&
            jSprite["defaultAnimation"].is_string())
        {
            c.currentAnimation = jSprite["defaultAnimation"].get<std::string>();
        }
        else if (c.animations.find("idle_south") != c.animations.end())
        {
            c.currentAnimation = "idle_south";
        }
        else if (!c.animations.empty())
        {
            c.currentAnimation = c.animations.begin()->first;
        }
        else
        {
            c.currentAnimation = "";
        }

        // 4. Resolve active sheet pointer
        if (!c.currentAnimation.empty() &&
            c.animations.find(c.currentAnimation) != c.animations.end())
        {
            c.sheet = &c.animations[c.currentAnimation];
        }
        else
        {
            c.sheet = nullptr;
        }

        c.lastAnimation = "";
        c.currentFrame  = 0;
        c.frameTimer    = 0.0f;

        // 5. Visual transforms
        if (jSprite.contains("scaleX"))    c.scaleX = jSprite["scaleX"];
        if (jSprite.contains("scaleY"))    c.scaleY = jSprite["scaleY"];
        if (jSprite.contains("rotation"))  c.rotation = jSprite["rotation"];

        if (jSprite.contains("pivotX"))    c.pivotX = jSprite["pivotX"];
        if (jSprite.contains("pivotY"))    c.pivotY = jSprite["pivotY"];

        if (jSprite.contains("pivot") && jSprite["pivot"].is_object())
        {
            const auto& jp = jSprite["pivot"];
            c.pivotX = jp.value("x", c.pivotX);
            c.pivotY = jp.value("y", c.pivotY);
        }

        if (jSprite.contains("feetOffsetFromBottom"))
            c.feetOffsetFromBottom = jSprite["feetOffsetFromBottom"];

        if (jSprite.contains("feet") && jSprite["feet"].is_object())
        {
            const auto& jf = jSprite["feet"];
            c.feetOffsetFromBottom =
                jf.value("offsetFromBottom", c.feetOffsetFromBottom);
        }

        m_components.Add(e, c);
 // Now that the SpriteComponent lives inside ECS storage, it is safe to point
// to its own internal animations map.
auto& storedSprite = m_components.Get<ECS::SpriteComponent>(e);

if (!storedSprite.currentAnimation.empty())
{
    auto it = storedSprite.animations.find(storedSprite.currentAnimation);
    storedSprite.sheet = (it != storedSprite.animations.end()) ? &it->second : nullptr;
}
else
{
    storedSprite.sheet = nullptr;
}
    }

    // ============================================================================
    // AI COMPONENT LOADERS
    // ============================================================================
    void EntityLoader::LoadAIState(ECS::Entity e, const json& j)
    {
        using namespace ECS;

        AIStateComponent comp{};

        if (j.contains("state") && j["state"].is_string())
        {
            const std::string s = j["state"];
            if      (s == "Idle")   comp.state = AIState::Idle;
            else if (s == "Patrol") comp.state = AIState::Patrol;
            else if (s == "Chase")  comp.state = AIState::Chase;
            else if (s == "Attack") comp.state = AIState::Attack;
            else if (s == "Flee")   comp.state = AIState::Flee;
        }

        comp.stateTimer = j.value("stateTimer", 0.0f);

        m_components.Add<AIStateComponent>(e, comp);
    }

    void EntityLoader::LoadAIPatrol(ECS::Entity e, const json& j)
    {
        using namespace ECS;

        AIPatrolComponent comp{};

        if (j.contains("waypoints") && j["waypoints"].is_array())
        {
            for (const auto& wp : j["waypoints"])
            {
                if (wp.is_array() && wp.size() == 2)
                {
                    comp.waypoints.emplace_back(
                        wp[0].get<float>(),
                        wp[1].get<float>()
                    );
                }
            }
        }

        comp.current   = j.value("current", 0);
        comp.waitTimer = j.value("waitTimer", 0.0f);

        m_components.Add<AIPatrolComponent>(e, comp);
    }

    void EntityLoader::LoadAITarget(ECS::Entity e, const json& j)
    {
        using namespace ECS;

        AITargetComponent comp{};
        if (j.contains("target"))
            comp.target = static_cast<Entity::ID>(j["target"].get<int>());

        m_components.Add<AITargetComponent>(e, comp);
    }

    void EntityLoader::LoadAIVision(ECS::Entity e, const json& j)
    {
        using namespace ECS;

        AIVisionComponent comp{};
        comp.radius         = j.value("radius", 200.0f);
        comp.loseSightTime  = j.value("loseSightTime", 1.0f);
        comp.loseSightTimer = j.value("loseSightTimer", 0.0f);

        m_components.Add<AIVisionComponent>(e, comp);
    }

    void EntityLoader::LoadAIMemory(ECS::Entity e, const json& j)
    {
        using namespace ECS;

        AIMemoryComponent comp{};
        comp.alerted           = j.value("alerted", false);
        comp.lastKnownX        = j.value("lastKnownX", 0.0f);
        comp.lastKnownY        = j.value("lastKnownY", 0.0f);
        comp.timeSinceLastSeen = j.value("timeSinceLastSeen", 0.0f);
        comp.maxMemoryTime     = j.value("maxMemoryTime", 1.5f);

        m_components.Add<AIMemoryComponent>(e, comp);
    }

    void EntityLoader::LoadAIBlock(ECS::Entity e, const json& j)
    {
        using namespace ECS;

        AIBlockComponent comp{};
        comp.canBlock                = j.value("canBlock", false);
        comp.blockChance             = j.value("blockChance", 0.0f);
        comp.blockCooldown           = j.value("blockCooldown", 0.0f);
        comp.blockDuration           = j.value("blockDuration", 0.0f);
        comp.minReactionTime         = j.value("minReactionTime", 0.0f);

        comp.blockWindup             = j.value("blockWindup", 0.18f);
        comp.blockRecovery           = j.value("blockRecovery", 0.24f);

        comp.cooldownTimer           = j.value("cooldownTimer", 0.0f);
        comp.windupTimer             = j.value("windupTimer", 0.0f);
        comp.activeTimer             = j.value("activeTimer", 0.0f);
        comp.recoveryTimer           = j.value("recoveryTimer", 0.0f);
        comp.impactAnimTimer         = j.value("impactAnimTimer", 0.0f);

        comp.justStartedBlock        = j.value("justStartedBlock", false);
        comp.inWindup                = j.value("inWindup", false);
        comp.inRecovery              = j.value("inRecovery", false);

        comp.shieldContactAdjusted   = j.value("shieldContactAdjusted", false);
        comp.originalHurtboxOffsetX  = j.value("originalHurtboxOffsetX", 0.0f);
        comp.originalHurtboxOffsetY  = j.value("originalHurtboxOffsetY", 0.0f);
        comp.originalHurtboxWidth    = j.value("originalHurtboxWidth", 0.0f);
        comp.originalHurtboxHeight   = j.value("originalHurtboxHeight", 0.0f);

        m_components.Add<AIBlockComponent>(e, comp);
    }

    void EntityLoader::LoadAIRanged(ECS::Entity e, const json& j)
    {
        using namespace ECS;

        AIRangedComponent comp{};
        comp.canShoot      = j.value("canShoot", false);
        comp.minRange      = j.value("minRange", 80.0f);
        comp.maxRange      = j.value("maxRange", 220.0f);
        comp.fireCooldown  = j.value("fireCooldown", 1.25f);
        comp.projectileType = j.value("projectileType", std::string{});
        comp.cooldownTimer = j.value("cooldownTimer", 0.0f);

        m_components.Add<AIRangedComponent>(e, comp);
    }

    void EntityLoader::LoadAIJump(ECS::Entity e, const json& j)
    {
        using namespace ECS;

        AIJumpComponent comp{};
        comp.canJump           = j.value("canJump", false);
        comp.jumpCooldown      = j.value("jumpCooldown", 0.75f);
        comp.minGapWidth       = j.value("minGapWidth", 24.0f);
        comp.maxGapWidth       = j.value("maxGapWidth", 96.0f);
        comp.minJumpUpHeight   = j.value("minJumpUpHeight", 16.0f);
        comp.maxJumpUpHeight   = j.value("maxJumpUpHeight", 128.0f);
        comp.minJumpDownHeight = j.value("minJumpDownHeight", 16.0f);
        comp.maxJumpDownHeight = j.value("maxJumpDownHeight", 160.0f);
        comp.cooldownTimer     = j.value("cooldownTimer", 0.0f);

        m_components.Add<AIJumpComponent>(e, comp);
    }

    void EntityLoader::LoadMovementMode(ECS::Entity e, const json& j)
    {
        using namespace ECS;

        MovementModeComponent comp{};

        if (j.contains("mode") && j["mode"].is_string())
        {
            const std::string mode = j["mode"].get<std::string>();

            if (mode == "Flying")
                comp.mode = MovementMode::Flying;
            else if (mode == "Hovering")
                comp.mode = MovementMode::Hovering;
            else
                comp.mode = MovementMode::Grounded;
        }

        m_components.Add<MovementModeComponent>(e, comp);
    }

    void EntityLoader::LoadLightSource(ECS::Entity e, const json& j)
    {
        ECS::LightSourceComponent c{};

        c.radiusTiles = j.value("radiusTiles", 6.0f);
        c.intensity   = j.value("intensity", 1.0f);
        c.falloff     = j.value("falloff", 1.0f);
        c.enabled     = j.value("enabled", true);
        c.dynamic     = j.value("dynamic", false);

        m_components.Add<ECS::LightSourceComponent>(e, c);
    }

    void EntityLoader::LoadCorpseComponent(ECS::Entity e, const json& j)
    {
        using namespace ECS;
    
        CorpseComponent comp{};
        comp.spriteID   = j.value("spriteID", "");
        comp.animation  = j.value("animation", "dead");
        m_components.Add<CorpseComponent>(e, comp);
    }

    void EntityLoader::LoadChestComponent(ECS::Entity e, const json& /*j*/)
    {
        ECS::ChestComponent c{};
        m_components.Add<ECS::ChestComponent>(e, c);
    }

} // namespace Game
