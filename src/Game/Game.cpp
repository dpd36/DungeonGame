#include "Game.h"
#include <iostream>
#include <SDL2/SDL_mixer.h>

// Forward declarations for test code
#include "Generation/TestChunkLoading.h"
#include "DebugSystem/DebugConfigLoader.h"
#include "DebugSystem/DebugConfig.h"
#include "DebugSystem/DebugOverlay.h"


Game::Game(SDL_Window* w, SDL_Renderer* r)
    : window(w), renderer(r),
      player(400.0f, 300.0f),
      freq(static_cast<double>(SDL_GetPerformanceFrequency())),
      prevCounter(SDL_GetPerformanceCounter())
{
    // Enemies will be spawned in Init() after audio setup
}

Game::~Game()
{
    Shutdown();
}

bool Game::Init()
{
    if (!window || !renderer) return false;
    
    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) {
        std::cerr << "Mix_OpenAudio failed: " << Mix_GetError() << "\n";
        return false;
    }
    // Load debug configuration
    DebugConfigLoader loader;
    loader.LoadFromFile("Config/DebugConfig.json");
    DebugConfig config = loader.GetConfig();
    // Spawn placeholder enemies after audio init
    enemies.emplace_back(550.0f, 550.0f);
    enemies.emplace_back(650.0f, 550.0f);
    // Apply config to overlay
    DebugOverlay::Get().ApplyConfig(config);
    
    return true;
}

void Game::Run()
{
    SDL_Event event;

    while (running)
    {
        Uint64 nowCounter = SDL_GetPerformanceCounter();
        float frameTime = static_cast<float>((nowCounter - prevCounter) / freq);
        prevCounter = nowCounter;

        if (frameTime > 0.1f) frameTime = 0.1f;
        accumulator += frameTime;

        // -------------------------
        // Event handling
        // -------------------------
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_QUIT) {
                running = false;
            }

            if (event.type == SDL_KEYDOWN)
            {
                bool ctrlHeld =
                    (SDL_GetModState() & KMOD_LCTRL) ||
                    (SDL_GetModState() & KMOD_RCTRL);

                DebugOverlay::Get().HandleToggleKey(event.key.keysym.sym, ctrlHeld);
            }
        }

        ProcessInput();
        Update(frameTime);

        // Fixed physics steps
        while (accumulator >= PHYSICS_STEP)
        {
            FixedUpdate(PHYSICS_STEP);
            accumulator -= PHYSICS_STEP;
        }

        Render();
        SDL_Delay(16);
    }
}

void Game::ProcessInput()
{
    player.UpdateInput();
}

void Game::Update(float dt)
{
    // Any variable-timestep updates here (rare)
}

void Game::FixedUpdate(float fixedDt)
{
    player.UpdatePhysics(fixedDt);

    for (auto& enemy : enemies) {
        enemy.Update(fixedDt, player);
    }

    ApplyGroundCollision(player);

    // Collision & damage
    for (auto it = enemies.begin(); it != enemies.end(); )
    {
        if (player.combat.CheckAndApplyDamageToEnemy(it->GetRect()))
        {
            it->TakeDamage(player.combat.ATTACK_DAMAGE);
            
            bool fromRight = player.GetX() > it->GetX();
            it->ApplyKnockback(fromRight);
            if (it->IsDead()) {
                std::cout << "Enemy defeated!" << std::endl;
                
                // Generate loot from the defeated enemy
                auto loot = it->GenerateLoot();
                for (auto& item : loot) {
                    dropSystem.AddItem(std::move(item));
                }
                
                it = enemies.erase(it);
                continue;
            }
        }
        ++it;
    }

    // Check if player picked up any items
    dropSystem.CheckPlayerCollisions(player);
}

void Game::ApplyGroundCollision(Player& player)
{
    if (player.GetY() < 550.0f) {
        player.SetOnGround(false);
    }
    if (player.GetY() >= 550.0f) {
        player.SetY(550.0f);
        player.SetVelocityY(0.0f);
        player.SetOnGround(true);
    }
}

void Game::Render() const
{
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    // Ground
    SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);
    SDL_Rect ground = {0, 570, 800, 30};
    SDL_RenderFillRect(renderer, &ground);

    // Debug overlay
    DebugOverlay::Get().Draw(renderer);

    // Player
    player.Render(renderer);

    // Enemies
    for (const auto& enemy : enemies) {
        enemy.Render(renderer);
    }

    // Items
    dropSystem.Render(renderer);

    SDL_RenderPresent(renderer);
}

void Game::Shutdown()
{
    if (Enemy::s_hitSound) {
        Mix_FreeChunk(Enemy::s_hitSound);
        Enemy::s_hitSound = nullptr;
    }
    Mix_CloseAudio();
    Mix_Quit();
}

static void ApplyGroundCollision(Player& player)
{
    if (player.GetY() < 550.0f) {
        player.SetOnGround(false);
    }
    if (player.GetY() >= 550.0f) {
        player.SetY(550.0f);
        player.SetVelocityY(0.0f);
        player.SetOnGround(true);
    }
}