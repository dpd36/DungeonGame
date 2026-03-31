/**
 * @file GameControlLoop.cpp
 * @brief Central game loop, fixed-step physics, variable-step logic, and rendering.
 *
 * GameControlLoop orchestrates input, physics, AI, collision resolution,
 * rendering, and subsystem coordination. It owns the Player instance and
 * manages all active enemies and items. This module is the highest-level
 * runtime controller in the engine.
 *
 * @note 2026-03-10 (SCRUM‑130)
 *       - Integrated TilesetLoader validation.
 *       - Added temporary test tilemap generation.
 *       - Introduced SpawnSafetySystem for safe entity spawning.
 *
 * @note 2026-03-13 (SCRUM‑132)
 *       - Updated player spawn logic to use TextureManager for collision box sizing.
 *       - Added enemy spawning with spawn safety.
 *       - Improved logging and initialization order.
 *
 * @note 2026-03-16 (Runtime Validation Cleanup)
 *       - Removed all std::cout debug output from input and initialization.
 *       - Standardized physics update order (input → fixed physics → variable logic → render).
 *       - Updated enemy integration to use temporary Enemy::Update(dt, player) signature.
 *       - Prepared GameControlLoop for upcoming ECS migration and unified collision layer.
 */
#include "Game/World/Generation/Levelgenerator.h" // NEW: temporary test hook for procedural generation
#include "Engine/Core/GameControlLoop.h"
#include "Engine/Resources/TilesetLoader.h"
#include "Game/World/TilemapLoader.h"
#include "Engine/Core/Logging/Log.h"
#include "Engine/Physics/CollisionSystem.h"
#include "Engine/DebugSystem/DebugOverlay.h"
#include "Game/World/SpawnSafetySystem.h"
#include "Engine/Rendering/TextureManager.h"
#include <format>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL.h>
// Enables use of TTF_Font, TTF_OpenFont, TTF_RenderText_Solid, etc.

// ============================================================================
// Constructor
// ----------------------------------------------------------------------------
// Initializes timing counters and creates the player.
// ============================================================================
GameControlLoop::GameControlLoop(Renderer* renderer)
    : renderer(renderer), tilemap(0, 0, 0, 0) // init with placeholder values.
{
    prevCounter = SDL_GetPerformanceCounter();
    freq = static_cast<double>(SDL_GetPerformanceFrequency());
}

// ============================================================================
// Init
// ----------------------------------------------------------------------------
// Loads tileset, initializes gameplay systems, and spawns enemies.
// ============================================================================
bool GameControlLoop::Init()
{
    // SCRUM‑130: Validate tileset loading
    {
        TilesetLoader loader;
        auto tileset = loader.Load("assets/Tiles/tileset_basic.json");

        if (!tileset)
        {
            Log::Error("GameControlLoop::Init - Failed to load default tileset");
            return false;
        }

        Log::Debug("GameControlLoop::Init - Default tileset loaded successfully");
    }


    // ------------------------------------------------------------------------
    // TEMP TEST: Run procedural level generation once to verify Task 3
    // ------------------------------------------------------------------------
    {
        LevelGenerator generator(50, 40, 10, 8, 16); // levelWidth, levelHeight, chunkWidth, chunkHeight, tileSize
        generator.SetDebugMode(true); // Shows logs so we can verify config-driven generation is running

        // Load difficulty config from Assets folder copied by CMake
        generator.LoadDifficultyConfig("Assets/Config/difficulty_test_hard.json");

        // Generate one level so chunk selection + difficulty logic actually runs
        LevelData generatedLevel = generator.GenerateLevel();

        if (!generatedLevel.isValid)
        {
            Log::Debug("GameControlLoop::Init - Generated level failed validation");
        }
        else
        {
            Log::Debug("GameControlLoop::Init - Generated level completed successfully");
        }
    }




    // ------------------------------------------------------------------------
    // TEMP: Create test tilemap (will be replaced by real map loading)
    // ------------------------------------------------------------------------
    {
        //TilemapLoader mapLoader;
        //tilemap = mapLoader.LoadTestMap();
        tilemap = Tilemap(50, 40, 16, 16); // width, height, tile size

        // Ensure everything starts non-solid
        for (int y = 0; y < tilemap.GetHeight(); ++y)
        {
            for (int x = 0; x < tilemap.GetWidth(); ++x)
            {
                tilemap.GetTile(x, y).isSolid = false;
            }
        }

        // Make tileY = 35 the ground row 
        int groundRow = 35;

        for (int x = 0; x < tilemap.GetWidth(); ++x)
        {
            tilemap.GetTile(x, groundRow).isSolid = true;
        }
    }

    // ------------------------------------------------------------------------
    // Spawn Player (with spawn safety net)
    // ------------------------------------------------------------------------
    {
        float spawnX = 100.0f;
        float spawnY = 560.0f; // spawn around the floor row by default

        // Query actual sprite size from TextureManager
        int spriteW = 0;
        int spriteH = 0;
        auto& texMgr = renderer->GetTextureManager();
        texMgr.QueryTextureSize("player", spriteW, spriteH);

        constexpr float COLLISION_SCALE = 0.55f;
        float collisionW = spriteW * COLLISION_SCALE;
        float collisionH = spriteH * COLLISION_SCALE;

        float safeY = SpawnSafetySystem::AdjustSpawnY(
            spawnX,
            spawnY,
            collisionH,
            tilemap
        );

        player = new Player(spawnX, safeY, collisionW, collisionH);

        if (!player)
        {
            Log::Error("GameControlLoop::Init - Failed to spawn player");
            return false;
        }

        Log::Debug("GameControlLoop::Init - Player spawned at (" +
                   std::to_string(spawnX) + ", " +
                   std::to_string(safeY) + ")");
    }

    // ------------------------------------------------------------------------
    // TEMP: Spawn multiple enemies (with spawn safety net)
    // ------------------------------------------------------------------------
    {
        std::vector<float> enemySpawnXs = {300.0f, 450.0f};
        float spawnY = 560.0f;

        for (float spawnX : enemySpawnXs)
        {
            float safeY = SpawnSafetySystem::AdjustSpawnY(
                spawnX,
                spawnY,
                32.0f, // enemy footprint height (physics) approximation
                tilemap
            );

            enemies.emplace_back(Enemy(spawnX, safeY));
            Log::Debug("GameControlLoop::Init - Enemy spawned at (" +
                       std::to_string(spawnX) + ", " +
                       std::to_string(safeY) + ")");
        }
    }

    pauseFont = TTF_OpenFont("Assets/Fonts/Groovy Pixel Demo.ttf", 24);

if (!pauseFont)
{
    Log::Error(std::string("Failed to load pause font: ") + TTF_GetError());
}
// Loads font once for pause menu → avoids repeated loading and improves performance

    return true;
}

// ============================================================================
// Run
// ----------------------------------------------------------------------------
// Main game loop using accumulator-based fixed timestep.
// ============================================================================
void GameControlLoop::Run()
{
    running = true;
    prevCounter = SDL_GetPerformanceCounter();

    while (running)
    {
        Uint64 current = SDL_GetPerformanceCounter();
        double deltaSeconds = (current - prevCounter) / freq;
        prevCounter = current;

        float dt = static_cast<float>(deltaSeconds);
        accumulator += dt;

        ProcessInput();

        // Fixed-step physics
        while (accumulator >= PHYSICS_STEP)
        {
            FixedUpdate(PHYSICS_STEP);
            accumulator -= PHYSICS_STEP;
        }

        // Variable-step logic
        Update(dt);

        // Render
        Render();
    }

    Shutdown();
}

// ============================================================================
// Shutdown
// ----------------------------------------------------------------------------
// Cleans up dynamically allocated resources.
// ============================================================================
void GameControlLoop::Shutdown()
{
    running = false;

    delete player;
    player = nullptr;

    if (pauseFont)
{
    TTF_CloseFont(pauseFont);
    pauseFont = nullptr;
}
// Frees font resource → prevents memory leaks
}

// ============================================================================
// ProcessInput
// ----------------------------------------------------------------------------
// Handles SDL events (quit, debug logging).
// ============================================================================
void GameControlLoop::ProcessInput()
{
    SDL_Event e;
    while (SDL_PollEvent(&e))
    {
        if (e.type == SDL_QUIT)
            running = false;

        if (e.type == SDL_KEYDOWN)
        {
            Log::Debug(
                std::string("Input: Key pressed: ") +
                SDL_GetKeyName(e.key.keysym.sym)
            );
        }

        if (e.type == SDL_MOUSEBUTTONDOWN)
        {
            Log::Debug("Input: Mouse click");
        }
    }const Uint8* keys = SDL_GetKeyboardState(NULL);
    // Reads the current keyboard snapshot once for this frame,
    // which keeps input handling centralized and avoids repeated SDL queries.

    bool pausePressed = keys[SDL_SCANCODE_ESCAPE] || keys[SDL_SCANCODE_P];
    // Checks both accepted pause keys,
    // which supports the task requirement for ESC or P to open the pause menu.

    if (pausePressed && !prevPausePressed)
    {
        isPaused = !isPaused;
        // Toggles pause only on the key-press edge,
        // which prevents rapid pause/unpause flickering while the key is held.
    }

    prevPausePressed = pausePressed;
    // Stores the previous pause-key state,
    // which enables stable one-press toggle behavior.

    if (isPaused)
    {
        bool up = keys[SDL_SCANCODE_UP] || keys[SDL_SCANCODE_W];
        bool down = keys[SDL_SCANCODE_DOWN] || keys[SDL_SCANCODE_S];
        bool confirm = keys[SDL_SCANCODE_RETURN] || keys[SDL_SCANCODE_SPACE];
        // Reads pause-menu navigation keys only while paused,
        // which keeps menu input separate from gameplay input and supports SRP.

        int mouseX = 0;
        int mouseY = 0;
        Uint32 mouseState = SDL_GetMouseState(&mouseX, &mouseY);
        bool mouseLeftPressed = (mouseState & SDL_BUTTON(SDL_BUTTON_LEFT)) != 0;
        // Reads mouse position and left-click state only while paused,
        // which keeps clickable menu behavior isolated to pause UI handling.

        const int maxOptions = 4;
        const int optionX = 270;
        const int optionWidth = 260;
        const int optionHeight = 40;
        const int optionStartY = 200;
        const int optionSpacing = 50;
        // Defines the clickable menu layout in one place,
        // which reduces duplication and keeps input aligned with the rendered menu.

        if (up && !prevUpPressed)
        {
            pauseSelection = (pauseSelection - 1 + maxOptions) % maxOptions;
            // Moves selection upward with wrap-around,
            // which satisfies keyboard navigation acceptance criteria.
        }

        if (down && !prevDownPressed)
        {
            pauseSelection = (pauseSelection + 1) % maxOptions;
            // Moves selection downward with wrap-around,
            // which satisfies keyboard navigation acceptance criteria.
        }

        // Update highlighted option from mouse hover
        for (int i = 0; i < maxOptions; ++i)
        {
            SDL_Rect optionRect = {
                optionX,
                optionStartY + (i * optionSpacing),
                optionWidth,
                optionHeight
            };

            bool mouseOverOption =
                mouseX >= optionRect.x &&
                mouseX < optionRect.x + optionRect.w &&
                mouseY >= optionRect.y &&
                mouseY < optionRect.y + optionRect.h;

            if (mouseOverOption)
            {
                pauseSelection = i;
                // Syncs visual selection with mouse hover,
                // which makes the menu feel responsive and intuitive to click.
            }
        }

        bool shouldActivateSelection = false;
        // Collects activation from either keyboard confirm or mouse click,
        // which lets both input methods share one action path.

        if (confirm && !prevConfirmPressed)
        {
            shouldActivateSelection = true;
            // Activates the currently selected option from keyboard input,
            // which preserves your existing space/enter behavior.
        }

        if (mouseLeftPressed && !prevMouseLeftPressed)
        {
            SDL_Rect selectedRect = {
                optionX,
                optionStartY + (pauseSelection * optionSpacing),
                optionWidth,
                optionHeight
            };

            bool clickedSelectedOption =
                mouseX >= selectedRect.x &&
                mouseX < selectedRect.x + selectedRect.w &&
                mouseY >= selectedRect.y &&
                mouseY < selectedRect.y + selectedRect.h;

            if (clickedSelectedOption)
            {
                shouldActivateSelection = true;
                // Activates the hovered menu option only when it is actually clicked,
                // which prevents accidental selection from mouse movement alone.
            }
        }

        if (shouldActivateSelection)
        {
            switch (pauseSelection)
            {
                case 0: // Resume
                    isPaused = false;
                    // Closes the pause menu and resumes the exact current game state,
                    // which satisfies the resume requirement without resetting gameplay.
                    break;

                case 1: // Restart Run
                {
                    delete player;
                    player = nullptr;
                    // Clears the old player instance first,
                    // which prevents leaking memory before creating the new run.

                    const float spawnX = 100.0f;
                    const float spawnY = 560.0f;
                    // Reuses the same base spawn idea as Init(),
                    // which keeps restart behavior consistent with the normal game start.

                    int spriteW = 0;
                    int spriteH = 0;
                    renderer->GetTextureManager().QueryTextureSize("player", spriteW, spriteH);
                    // Reads the real player sprite size from the renderer system,
                    // which avoids hard-coding collision dimensions and keeps data flow centralized.

                    constexpr float COLLISION_SCALE = 0.55f;
                    const float collisionW = spriteW * COLLISION_SCALE;
                    const float collisionH = spriteH * COLLISION_SCALE;
                    // Recomputes collision size the same way Init() does,
                    // which keeps player construction consistent and reduces future bugs.

                    const float safeY = SpawnSafetySystem::AdjustSpawnY(
                        spawnX,
                        spawnY,
                        collisionH,
                        tilemap
                    );
                    // Uses the spawn safety system instead of directly placing the player,
                    // which avoids unsafe respawns and follows your low-coupling design.

                    player = new Player(spawnX, safeY, collisionW, collisionH);
                    // Recreates the player with the correct constructor signature,
                    // which preserves the intended physics setup.

                    enemies.clear();
                    // Clears existing enemies for the new run,
                    // which helps reset the gameplay state for restart.

                    enemies.emplace_back(Enemy(300.0f, SpawnSafetySystem::AdjustSpawnY(300.0f, 560.0f, 32.0f, tilemap)));
                    enemies.emplace_back(Enemy(450.0f, SpawnSafetySystem::AdjustSpawnY(450.0f, 560.0f, 32.0f, tilemap)));
                    // Respawns the same temporary enemies used by Init(),
                    // which makes restart behave more like a true fresh run.

                    dropSystem.Clear();
                    // Resets the item drop system through its own public interface,
                    // which keeps item storage encapsulated.

                    pauseSelection = 0;
                    isPaused = false;
                    // Resets pause menu state and resumes gameplay,
                    // which completes the restart action cleanly.
                    break;
                }

                case 2: // Main Menu
                    running = false;
                    // Temporarily exits the loop for now,
                    // which is a safe placeholder until a real main-menu transition is added.
                    break;

                case 3: // Quit Game
                    running = false;
                    // Ends the application cleanly from the pause menu,
                    // which satisfies the quit requirement.
                    break;
            }
        }

        prevUpPressed = up;
        prevDownPressed = down;
        prevConfirmPressed = confirm;
        prevMouseLeftPressed = mouseLeftPressed;
        // Saves previous input states,
        // which prevents repeated actions from held keys or held mouse clicks.
    }
    else
    {
        prevUpPressed = false;
        prevDownPressed = false;
        prevConfirmPressed = false;
        prevMouseLeftPressed = false;
        // Resets pause-menu edge detection while unpaused,
        // which prevents stale menu input from carrying into the next pause session.
    }

    // Prevents gameplay input when paused,
    if (!isPaused && player)
        player->UpdateInput();
}

// ============================================================================
// Update (variable timestep)
// ----------------------------------------------------------------------------
// Handles non-physics logic: player FSM, enemy AI, item updates.
// ============================================================================
void GameControlLoop::Update(float dt)
{
    // Stops enemy AI and any variable updates → full freeze
    if (isPaused) return;
    // Enemy AI runs in variable timestep (uses player position for decisions)
    if (player)
    {
        for (auto& enemy : enemies)
            enemy.Update(dt, *player);
    }
}

// ============================================================================
// FixedUpdate (fixed timestep)
// ----------------------------------------------------------------------------
// Handles deterministic physics: movement + tile collisions.
// ============================================================================
void GameControlLoop::FixedUpdate(float fixedDt)
{
    // Stops ALL physics, collision, combat → guarantees frozen world state
    if (isPaused) return;
    // ----------------------------
    // Player Physics + Collision
    // ----------------------------
    if (player)
    {
        // --------------------------------------------------------------------
        // 1. Player physics (gravity + FSM + movement)
        // --------------------------------------------------------------------
        player->UpdatePhysics(fixedDt);

        // --------------------------------------------------------------------
        // 2. FINAL VELOCITY CLAMP (CRITICAL)
        // --------------------------------------------------------------------
        // The FSM overwrites fall speed inside Player::UpdatePhysics.
        // If we do not clamp here, collision sees an unclamped velocity
        // (e.g., 700), causing tunneling through the floor.
        player->velocityY = std::min(player->velocityY, player->MAX_FALL_SPEED);

        // --------------------------------------------------------------------
        // 3. Build AABB from updated position
        // --------------------------------------------------------------------
        AABB box = player->GetAABB();

        // --------------------------------------------------------------------
        // 4. Reset grounded state (collision resolver will set it)
        // --------------------------------------------------------------------
        bool grounded = false;

        // --------------------------------------------------------------------
        // 5. Resolve collisions (writes into box, vx, vy, grounded)
        // --------------------------------------------------------------------
        float vx = player->velocityX;
        float vy = player->velocityY;

        ResolveTileCollisionsFloat(box, vx, vy, fixedDt, grounded, tilemap);

        // --------------------------------------------------------------------
        // 6. Apply corrected physics back to player
        // --------------------------------------------------------------------
        player->positionX = box.x + box.w * 0.5f; // feet-centered X
        player->positionY = box.y + box.h;        // feet Y
        player->velocityX = vx;
        player->velocityY = vy;
        player->SetOnGround(grounded);
    }

    // ----------------------------
    // Combat Resolution
    // ----------------------------
    if (player)
    {
        for (auto it = enemies.begin(); it != enemies.end(); )
        {
            AABB e = it->GetAABB();

            if (player->combat.CheckAndApplyDamageToEnemy(e.x, e.y, e.w, e.h))
            {
                bool fromRight = player->GetX() > it->GetX();
                it->ApplyKnockback(fromRight);
                it->TakeDamage(player->combat.ATTACK_DAMAGE);

                if (it->IsDead())
                {
                    auto loot = it->GenerateLoot();
                    for (auto& item : loot)
                        dropSystem.AddItem(std::move(item));

                    it = enemies.erase(it);
                    continue;
                }
            }
            ++it;
        }
    }
}

// ============================================================================
// Render
// ----------------------------------------------------------------------------
// Draws world, player, enemies, items, and debug overlay.
// ============================================================================
void GameControlLoop::Render() const
{
    renderer->Clear();

    // TEMPORARY GROUND (until tilemap rendering is complete)
    SDL_Rect ground = {0, 560, 800, 40};
    SDL_SetRenderDrawColor(renderer->GetSDLRenderer(), 0, 255, 0, 255);
    SDL_RenderFillRect(renderer->GetSDLRenderer(), &ground);

    // Player
    if (player)
        renderer->RenderPlayer(*player);

    // Enemies
    renderer->RenderEnemies(enemies);

    // Items
    renderer->RenderItems(dropSystem.GetItems());

    // Debug overlay
    DebugOverlay::Get().Draw(renderer->GetSDLRenderer());

    if (isPaused)
{
    SDL_Renderer* r = renderer->GetSDLRenderer();

    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, 0, 0, 0, 160);

    SDL_Rect overlay = {0, 0, 800, 600};
    SDL_RenderFillRect(r, &overlay);
    // Dark overlay → keeps gameplay visible but dimmed

    SDL_Rect panel = {250, 150, 300, 300};
    SDL_SetRenderDrawColor(r, 40, 40, 40, 255);
    SDL_RenderFillRect(r, &panel);
    // Menu background → visual separation

     // -------------------------
        // Menu options text
        // -------------------------
        const char* options[4] = {
            "Resume",
            "Restart Run",
            "Main Menu",
            "Quit Game"
        };

    // Highlight selection
    for (int i = 0; i < 4; i++)
    {
        SDL_Color color = (i == pauseSelection)
                ? SDL_Color{255, 215, 0, 255}   // Highlighted option
                : SDL_Color{255, 255, 255, 255};

            // Create text surface
            SDL_Surface* surface = TTF_RenderText_Solid(
                pauseFont,
                options[i],
                color
            );

            if (!surface) continue;
            // Safety check → prevents crash if font fails

            SDL_Texture* texture = SDL_CreateTextureFromSurface(r, surface);

            if (!texture)
            {
                SDL_FreeSurface(surface);
                continue;
            }

            // Center text horizontally
            SDL_Rect rect = {
                400 - surface->w / 2,
                200 + (i * 50),
                surface->w,
                surface->h
            };

            SDL_RenderCopy(r, texture, nullptr, &rect);
            // Draws menu text → makes options visible and readable

            SDL_DestroyTexture(texture);
            SDL_FreeSurface(surface);
            // Cleans up temp resources → avoids memory leaks
    }
    // Simple visual highlight → satisfies “selected option visible”
}

    renderer->Present();
}

void RenderText(SDL_Renderer* renderer, TTF_Font* font, const std::string& text, int x, int y, SDL_Color color)
{
    SDL_Surface* surface = TTF_RenderText_Solid(font, text.c_str(), color);
    if (!surface) return;

    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
    if (!texture)
    {
        SDL_FreeSurface(surface);
        return;
    }

    SDL_Rect rect = { x, y, surface->w, surface->h };

    SDL_RenderCopy(renderer, texture, nullptr, &rect);

    SDL_DestroyTexture(texture);
    SDL_FreeSurface(surface);
}
// Renders simple text safely → keeps implementation minimal and avoids extra dependencies
