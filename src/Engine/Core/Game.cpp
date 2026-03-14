#include "Engine/Core/Game.h"
#include <iostream>

// Forward declarations for test code
#include "Tests/TestChunkLoading.h"

#include "Engine/Resources/DebugConfigLoader.h"
#include "Engine/Resources/DebugConfig.h"
#include "Engine/DebugSystem/DebugOverlay.h"



Game::Game(SDL_Window* w, SDL_Renderer* r)
    : window(w), renderer(r),
      player(400.0f, 300.0f),
      freq(static_cast<double>(SDL_GetPerformanceFrequency())),
      prevCounter(SDL_GetPerformanceCounter())
{
    // Spawn placeholder enemies
    enemies.emplace_back(550.0f, 550.0f);
    enemies.emplace_back(650.0f, 550.0f);
}

Game::~Game()
{
    Shutdown();
}

bool Game::Init()
{
    if (!window || !renderer) return false;
    // Load debug configuration
    DebugConfigLoader loader;
    loader.LoadFromFile("Config/DebugConfig.json");
    DebugConfig config = loader.GetConfig();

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
    // --- Player physics ---
    player.UpdatePhysics(fixedDt);

    // --- Enemy updates ---
    for (auto& enemy : enemies) {
        enemy.Update(fixedDt, player);
    }

    // --- Temporary ground collision (until PhysicsSystem exists) ---
    ApplyGroundCollision(player);

    // --- Combat: Player attacks Enemy ---
    for (auto it = enemies.begin(); it != enemies.end(); )
    {
        float ex, ey, ew, eh;
        it->GetWorldRect(ex, ey, ew, eh);

        if (player.combat.CheckAndApplyDamageToEnemy(ex, ey, ew, eh))
        {
            it->TakeDamage(player.combat.ATTACK_DAMAGE);

            if (it->IsDead()) {
                std::cout << "Enemy defeated!\n";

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

    // --- Item pickup ---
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

    // --- Ground (temporary) ---
    SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);
    SDL_Rect ground = {0, 570, 800, 30};
    SDL_RenderFillRect(renderer, &ground);

    // --- Debug overlay ---
    DebugOverlay::Get().Draw(renderer);

    // --- Player (temporary box renderer) ---
    {
        float px, py, pw, ph;
        player.GetWorldRect(px, py, pw, ph);

        SDL_FRect playerRect = { px, py, pw, ph };
        SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255); // green
        SDL_RenderFillRectF(renderer, &playerRect);
    }

    // --- Enemies (temporary box renderer) ---
    SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
    for (const auto& enemy : enemies)
    {
        float ex = enemy.GetX() - enemy.GetWidth() * 0.5f;
        float ey = enemy.GetY() - enemy.GetHeight();
        float ew = enemy.GetWidth();
        float eh = enemy.GetHeight();

        SDL_FRect enemyRect = { ex, ey, ew, eh };
        SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255); // red
        SDL_RenderFillRectF(renderer, &enemyRect);
    }

    // --- Items (temporary box renderer) ---
    SDL_SetRenderDrawColor(renderer, 255, 255, 0, 255);

    for (const auto& item : dropSystem.GetItems())
    {
        float x, y, w, h;
        item->GetWorldRect(x, y, w, h);

        SDL_Rect r = { static_cast<int>(x),
                    static_cast<int>(y),
                    static_cast<int>(w),
                    static_cast<int>(h) };

        SDL_RenderFillRect(renderer, &r);
    }

}


void Game::Shutdown()
{
    // Cleanup if needed (resources, etc.)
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
// PlayerRenderer.h
class PlayerRenderer {
public:
    void Draw(SDL_Renderer* r, const Player& p) const;
};

// PlayerRenderer.cpp
void PlayerRenderer::Draw(SDL_Renderer* r, const Player& p) const
{
    float x, y, w, h;
    p.GetWorldRect(x, y, w, h);

    SDL_Rect rect = {(int)x, (int)y, (int)w, (int)h};
    SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
    SDL_RenderFillRect(r, &rect);
}
