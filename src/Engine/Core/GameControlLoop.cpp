#include "Engine/Core/GameControlLoop.h"
#include "Tests/TestChunkLoading.h"

GameControlLoop::GameControlLoop(Renderer* renderer)
    : renderer(renderer)
{
    prevCounter = SDL_GetPerformanceCounter();
    freq = static_cast<double>(SDL_GetPerformanceFrequency());

    // Construct Player properly
    player = new Player(0.0f, 0.0f);
}

bool GameControlLoop::Init()
{
    // TODO: load player, enemies, items, world, etc.
    // Example: TestChunkLoading::RunAllTests();
    return true;
}

void GameControlLoop::Run()
{
    running = true;

    while (running)
    {
        Uint64 current = SDL_GetPerformanceCounter();
        double deltaSeconds = (current - prevCounter) / freq;
        prevCounter = current;

        float dt = static_cast<float>(deltaSeconds);
        accumulator += dt;

        ProcessInput();

        while (accumulator >= PHYSICS_STEP)
        {
            FixedUpdate(PHYSICS_STEP);
            accumulator -= PHYSICS_STEP;
        }

        Update(dt);
        Render();
    }
}

void GameControlLoop::Shutdown()
{
    running = false;
}

void GameControlLoop::ProcessInput()
{
    // TODO: hook into InputSystem / SDL events
}

void GameControlLoop::Update(float dt)
{
    // TODO: non‑physics updates (AI, animations, etc.)
    (void)dt;
}

void GameControlLoop::FixedUpdate(float fixedDt)
{
    // TODO: physics, movement, collisions
    (void)fixedDt;
}

void GameControlLoop::ApplyGroundCollision(Player& player)
{
    // TODO: simple ground clamp / collision
    (void)player;
}

void GameControlLoop::Render() const
{
    // ------------------------------------------------------------------------
    // Begin frame (Renderer controls SDL_RenderClear)
    // ------------------------------------------------------------------------
    renderer->Clear();

    // ------------------------------------------------------------------------
    // WORLD RENDERING
    // ------------------------------------------------------------------------

    // 1. Tilemap (SCRUM‑44 will enable this)
    // renderer->RenderTilemap(world.GetTilemap());

    // 2. Temporary ground (until tilemap fully replaces it)
    SDL_Rect ground = {0, 570, 800, 30};
    SDL_SetRenderDrawColor(renderer->GetSDLRenderer(), 0, 255, 0, 255);
    SDL_RenderFillRect(renderer->GetSDLRenderer(), &ground);

    // 3. Player
    renderer->RenderPlayer(*player);

    // 4. Enemies
    renderer->RenderEnemies(enemies);

    // 5. Dropped items
    renderer->RenderItems(dropSystem.GetItems());

    // ------------------------------------------------------------------------
    // DEBUG OVERLAY
    // ------------------------------------------------------------------------
    DebugOverlay::Get().Draw(renderer->GetSDLRenderer());

    // ------------------------------------------------------------------------
    // End frame (Renderer controls SDL_RenderPresent)
    // ------------------------------------------------------------------------
    renderer->Present();
}

