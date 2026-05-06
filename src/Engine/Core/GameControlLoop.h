#pragma once

/**
 * ============================================================================
 * @file GameControlLoop.h
 * @brief Pure runtime loop: ECS, physics, rendering, input, UI.
 *
 * OVERVIEW
 * --------
 * GameControlLoop is the authoritative owner of ALL runtime systems.
 * It does NOT load maps or perform file I/O. All world-loading is handled
 * by GameLoader, which produces a fully constructed LoadedGame.
 *
 * GameControlLoop consumes that LoadedGame and becomes the central
 * orchestrator of:
 *
 *   • ECS registry + component manager
 *   • Fixed-step physics simulation
 *   • Variable-step logic updates
 *   • Rendering pipeline
 *   • Runtime entity spawning (SpawnConductor)
 *   • Input processing
 *   • UI runtime system (UIManager + UIScreens)
 *
 * IMPLEMENTATION LAYOUT
 * ---------------------
 * The runtime is intentionally split across multiple translation units under
 * src/Engine/Core/GameControlLoop/ to keep responsibilities focused:
 *   • GameControlLoop.Init.cpp         : bootstrap + system registration
 *   • GameControlLoop.Input.cpp        : SDL event routing + UI/game input
 *   • GameControlLoop.Loop.cpp         : run/update/fixed/render orchestration
 *   • GameControlLoop.WorldRuntime.cpp : world install + mode/runtime helpers
 *   • GameControlLoop.WorldBuild.cpp   : NewGameOptions -> LoadedGame
 *   • GameControlLoop.Save.cpp         : save serialization + save file ops
 *   • GameControlLoop.Load.cpp         : save parsing + world reconstruction
 *   • GameControlLoop.Lifecycle.cpp    : clear world + shutdown
 *   • GameControlLoop.cpp              : globals + constructor
 *
 * ============================================================================
 * RUNTIME SYSTEM ARCHITECTURE — FUTURE EXPANSION MAP
 * ============================================================================
 *
 * This header documents not only the systems that exist today, but also
 * the systems that WILL exist as the engine evolves. This ensures that
 * future contributors understand the intended architecture and avoid
 * introducing drift or ad-hoc subsystems.
 *
 * ---------------------------------------------------------------------------
 * 1. LIGHTING SYSTEM (FUTURE — RENDERING PHASE)
 * ---------------------------------------------------------------------------
 * Dynamic lighting will run after animation and before final rendering.
 * Responsibilities:
 *   • Torch lights, lava glow, fire, spell lights
 *   • Lightmap generation
 *   • Occlusion + attenuation
 *   • Flicker/noise simulation
 *
 * ---------------------------------------------------------------------------
 * 2. AUDIO SYSTEM (FUTURE — LOGIC PHASE)
 * ---------------------------------------------------------------------------
 * Runtime audio playback:
 *   • Footsteps, combat sounds, ambient loops
 *   • Positional audio (listener = camera)
 *   • UI sound effects
 *
 * ---------------------------------------------------------------------------
 * 3. UI SYSTEM (CURRENT + FUTURE — RENDERING PHASE)
 * ---------------------------------------------------------------------------
 * HUD + interface rendering:
 *   • CURRENT:
 *       - UIManager + UIScreen stack
 *       - UI mode that freezes gameplay logic/physics
 *       - UI overlay rendering after world, before DebugOverlay
 *   • FUTURE:
 *       - Health bars, mana, stamina
 *       - Inventory UI
 *       - Dialogue windows
 *       - Quest log
 *
 * Renders AFTER world, BEFORE DebugOverlay.
 *
 * ---------------------------------------------------------------------------
 * 4. MENU / GAME STATE SYSTEM (FUTURE — LOGIC + RENDER)
 * ---------------------------------------------------------------------------
 * Handles:
 *   • Pause menu
 *   • Settings menu
 *   • Save/load screens
 *   • Game state transitions
 *
 * ---------------------------------------------------------------------------
 * 5. EVENT SYSTEM (FUTURE — LOGIC PHASE)
 * ---------------------------------------------------------------------------
 * Central dispatcher for:
 *   • Room triggers
 *   • Timers
 *   • Scripted events
 *   • Quest triggers
 *
 * Will enqueue SpawnRequests into the runtime Spawner.
 *
 * ---------------------------------------------------------------------------
 * 6. SCRIPTING SYSTEM (FUTURE — LOGIC PHASE)
 * ---------------------------------------------------------------------------
 * High-level control layer:
 *   • Lua/Python/custom DSL
 *   • Cutscenes
 *   • Quest logic
 *   • AI behaviors
 *
 * Runs early in Update() to enqueue actions/spawns.
 *
 * ---------------------------------------------------------------------------
 * 7. PARTICLE SYSTEM (FUTURE — RENDERING PHASE)
 * ---------------------------------------------------------------------------
 * Visual effects:
 *   • Fire embers, smoke, sparks
 *   • Magic particles
 *   • Weather particles (rain, snow)
 *
 * Runs AFTER lighting, BEFORE UI.
 *
 * ---------------------------------------------------------------------------
 * 8. WEATHER SYSTEM (FUTURE — LOGIC + RENDER)
 * ---------------------------------------------------------------------------
 * Controls:
 *   • Fog, rain, snow, wind
 *   • Ambient light shifts
 *   • Weather-based particle emitters
 *
 * ---------------------------------------------------------------------------
 * 9. POST-PROCESSING SYSTEM (FUTURE — FINAL RENDER PASS)
 * ---------------------------------------------------------------------------
 * Screen-space effects:
 *   • Bloom
 *   • Vignette
 *   • CRT filters
 *   • Color grading
 *
 * Runs AFTER RendererSystem, BEFORE UI.
 *
 * ---------------------------------------------------------------------------
 * 10. SAVE/LOAD SYSTEM (FUTURE — LOGIC PHASE)
 * ---------------------------------------------------------------------------
 * Serializes:
 *   • ECS registry
 *   • Components
 *   • Player + world state
 *
 * Triggered by menu or script events.
 *
 * ---------------------------------------------------------------------------
 * 11. SPAWN SYSTEM (CURRENT + FUTURE)
 * ---------------------------------------------------------------------------
 * SpawnConductor is invoked:
 *   • In Init() for static spawns
 *   • In Update() for dynamic spawns
 *
 * Future event systems will enqueue SpawnRequests into the runtime Spawner.
 *
 * ---------------------------------------------------------------------------
 * SUMMARY
 * ---------------------------------------------------------------------------
 * GameControlLoop is the runtime brain of the engine.
 * ALL runtime systems — logic, physics, rendering, audio, UI, events,
 * scripting, particles, lighting, post-processing — belong here.
 *
 * This documentation ensures that future contributors understand not only
 * the current architecture, but the intended long-term structure.
 *
 * ============================================================================
 */

#include <functional>
#include <memory>
#include <string>
#include <vector>
#include <SDL.h>

#include "Game/World/Tilemap.h"
#include "Game/World/WorldGrid.h"
#include "Game/World/Lightmap.h"
#include "Engine/Physics/TilemapCollision.h"
#include "Game/World/GameLoader.h"
#include "Game/World/RoomGraph.h"

#include "Engine/Rendering/Renderer.h"
#include "Engine/Rendering/Camera.h"
#include "Engine/Rendering/Camera3D.h"
#include "Engine/Audio/AudioManager.h"
#include "Game/UI/UIManager.h"
#include "Game/UI/MainMenuScreen.h"
#include "Game/UI/ScreenNewGameWorld.h"
#include "ECS/Systems/UIInputSystem.h"
#include "ECS/Systems/UIMouseInput.h"
#include "Game/UI/DebugConsoleUI.h"
#include "Game/Debug/DebugCommandExecutor.h"
#include "Game/Debug/DebugSpawnService.h"

#include "Game/System/SystemLoader/SystemLoader.h"
#include "Game/World/EntityLoader.h"

namespace ECS
{
    class EntityRegistry;
    class ComponentManager;
    class SystemManager;
}

namespace Game
{
    class GameControlLoop
    {
    public:
        explicit GameControlLoop(Engine::Renderer* renderer);

        // Init receives a fully loaded world from GameLoader (by value for ownership transfer)
        bool Init(Game::LoadedGame game,
                  SystemLoader* systemLoader,
                  Game::AudioManager* audioManager);

        void Run();
        void Shutdown();
        void Quit() { running = false; }
        void RequestHitstop(float seconds);

        // Fully clears the current runtime world.
        // This is used when leaving gameplay and going back to the main menu.
        void ClearWorld();

        // Registers the factory used to build a fresh world when the player
        // starts a new game after returning to the main menu.
        void SetWorldFactory(std::function<Game::LoadedGame()> factory);


        enum class GameMode
        {
            Gameplay,
            UI
        };

        // Current mode (default = Gameplay)
        GameMode GetMode() const { return m_mode; }

    private:
        void ProcessInput();
        void Update(float dt);
        void FixedUpdate(float fixedDt);
        void Render() const;
        void EnterUIMode();
        void ExitUIMode();
        void LoadWorld(Game::LoadedGame game);
        Game::LoadedGame BuildWorldFromOptions(const NewGameOptions& opts) const;
        std::vector<std::string> ListSaveFiles() const;
        bool SaveOptionsSnapshot(const std::string& filename,
                     const NewGameOptions& opts) const;
        bool LoadSaveFile(const std::string& filename,
                  Game::LoadedGame& outLoaded,
                  NewGameOptions& outOpts) const;
        bool DeleteSaveFile(const std::string& filename) const;
        bool IsLocalPlayerDead() const;

        // Currently a no-op; kept for future spawn debug overlays
        void DrawSpawnDebugOverlay(SDL_Renderer* sdlRenderer) const;

    private:
        Engine::Renderer* renderer;

        Game::Tilemap tilemap;
        Game::WorldGrid worldGrid;
        Game::RoomGraph roomGraph;
        Game::Lightmap runtimeLightmap;
        std::unique_ptr<Game::TilemapCollision> collisionOracle;
        std::unique_ptr<Game::EntityLoader> entityLoader;

        // UIManager is a GAME-LEVEL runtime system owned by GameControlLoop.
        // It is injected with InputSystem and RendererSystem during Init().
        std::unique_ptr<Game::UIManager> uiManagerInstance;
        Game::UIManager* uiManager = nullptr;

        ECS::UIInputSystem uiInputSystem;
        ECS::UIMouseInput  uiMouseInput;

        Engine::Camera camera;
        Engine::Camera3D camera3D;

        // Prevent random systems from changing runtime state directly.
        GameMode m_mode = GameMode::Gameplay;

        bool   running      = false;
        float  accumulator  = 0.0f;
        Uint64 prevCounter  = 0;
        double freq         = 0.0;
        float hitstopTimer = 0.0f;
        // True once the player has entered gameplay at least once.
        // Used to suppress world rendering behind the initial main menu.
        bool   m_gameplayStarted  = false;
        bool   m_deathPopupShown  = false;

        // Factory for rebuilding the world when the player starts a new game
        // after returning to the main menu.
        std::function<Game::LoadedGame()> m_worldFactory;
        NewGameOptions m_lastNewGameOptions{};
        
        std::unique_ptr<Game::DebugCommandExecutor> debugCommandExecutor;
        // Owns the command executor, which keeps command parsing out of the UI.

        std::unique_ptr<Game::DebugConsoleUI> debugConsole;
        // Owns the always-available debug console overlay, which lets the
        // console open without switching into full UI mode.
        std::unique_ptr<DebugSpawnService> debugSpawnService;

        Game::AudioManager* m_audioManager = nullptr;
        // Non-owning pointer to AudioManager owned by main.cpp.
    };
} // namespace Game
