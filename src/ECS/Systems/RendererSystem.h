#pragma once

#include "ECS/System.h"
#include <SDL2/SDL.h>
#include "Engine/Rendering/FontSystem.h"

// Forward declarations with correct namespaces
namespace Engine
{
    class Renderer;
    class Camera;
}

namespace Game
{
    enum class UIFontPreset
    {
        Default,
        Compact,
        Numeric,
        Title
    };

    const char* ToFontId(UIFontPreset preset);

    class WorldGrid;
    class TileRenderer;
    class BackdropRenderer;
    class Lightmap;
    class RoomGraph;
    struct DeathPopupScreenRenderData;
    struct MainMenuScreenRenderData;
    struct PauseMenuScreenRenderData;
    struct SaveLoadScreenRenderData;
    struct ConfirmationDialogScreenRenderData;

    /**
     * ============================================================================
     * @file RendererSystem.h
     * @brief Unified ECS rendering system driven entirely by LayerRegistry.
     *
     * OVERVIEW (SCRUM‑239)
     * --------------------
     * RendererSystem is the *single owner* of the entire render pipeline.
     * All rendering order, visibility, and parallax behavior are determined
     * exclusively by SceneLayerSchema.json via LayerRegistry.
     *
     * Supported layer types:
     *   • Tile      – background, terrain, etc.
     *   • Entity    – sprite entities with SpriteComponent + TransformComponent
     *   • Overlay   – UI‑like world overlays (future expansion)
     *   • Debug     – debug visualization layers
     *
     * RendererSystem performs a single unified pass:
     *
     *      for each layer in LayerRegistry (sorted by order):
     *          if Tile:    TileRenderer::RenderTileLayer(...)
     *          if Entity:  render all sprite entities assigned to this layer
     *          if Overlay: (reserved for future overlay renderer)
     *          if Debug:   DebugOverlay::RenderLayer(...)
     *
     * COORDINATE CONTRACT
     * --------------------
     * • Transform.x / Transform.y = FEET position in WORLD SPACE (pixels)
     * • Camera.GetX/Y()           = CAMERA TOP‑LEFT in WORLD SPACE (pixels)
     * • TileRenderer receives camera top‑left in world space
     *
     * RESPONSIBILITIES
     * ----------------
     * • Apply camera + parallax transform to all world‑space positions
     * • Render tile layers via TileRenderer (per‑layer, not all at once)
     * • Render sprite entities in deterministic LayerRegistry order
     * • Apply scaling, pivot, and feet‑offset correction
     * • Integrate debug layers as first‑class layers
     *
     * NON‑RESPONSIBILITIES
     * ---------------------
     * • Animation playback (AnimationSystem)
     * • Animation selection (AnimationSelectionSystem)
     * • Texture ownership (TextureManager)
     * • Physics or collision
     * • TilemapSystem rendering (removed in SCRUM‑239)
     *
     * ============================================================================
     */
    class RendererSystem : public ECS::System
    {
    public:
        RendererSystem()
            : ECS::System(ECS::SystemPhase::Render)
        {}

        RendererSystem(Engine::Renderer* renderer,
                       Engine::Camera* camera,
                       WorldGrid* world,
                       TileRenderer* tileRenderer,
                       BackdropRenderer* backdropRenderer)
            : ECS::System(ECS::SystemPhase::Render)
            , m_renderer(renderer)
            , m_camera(camera)
            , m_world(world)
            , m_tileRenderer(tileRenderer)
            , m_backdropRenderer(backdropRenderer)
        {}

        // Dependency injection
        void SetRenderer(Engine::Renderer* r)      { m_renderer = r; }
        void SetCamera(Engine::Camera* c)          { m_camera = c; }
        void SetWorld(WorldGrid* w)                { m_world = w; }
        void SetRoomGraph(RoomGraph* graph)        { m_roomGraph = graph; }
        void SetTileRenderer(TileRenderer* tr);
        void SetLightmap(const Lightmap* lightmap);
        void SetBackdropRenderer(BackdropRenderer* br) { m_backdropRenderer = br; }

        // Returns the underlying SDL_Renderer for low-level drawing (e.g., UI buttons).
        SDL_Renderer* GetSDLRenderer() const;

        // Returns the FontSystem for text rendering.
        Engine::FontSystem* GetFontSystem() const;

        // Returns the logical render size set by SDL_RenderSetLogicalSize.
        void GetLogicalSize(int& w, int& h) const;

        // Draws a filled rectangle in the given color.
        void DrawFilledRect(const SDL_Rect& rect, SDL_Color color) const;

        // Draws a rectangle outline in the given color.
        void DrawRect(const SDL_Rect& rect, SDL_Color color) const;

        // Draws text centered inside bounds via FontSystem.
        void DrawTextCentered(const std::string& fontId, const std::string& text,
                              const SDL_Rect& bounds, SDL_Color color) const;
        void DrawTextCentered(UIFontPreset fontPreset, const std::string& text,
                      const SDL_Rect& bounds, SDL_Color color) const;

        // Draws a texture centered inside bounds.
        void DrawTextureCentered(SDL_Texture* texture, const SDL_Rect& bounds) const;

        void DrawTexture(SDL_Texture* texture,
                         const SDL_Rect* src,
                         const SDL_Rect& dst) const;

        // Screen-level UI orchestration methods (implemented via Render* helpers).
        void RenderMainMenuScreen(const MainMenuScreenRenderData& data) const;
        void RenderPauseMenuScreen(const PauseMenuScreenRenderData& data) const;
        void RenderDeathPopupScreen(const DeathPopupScreenRenderData& data) const;
        void RenderSaveLoadScreen(const SaveLoadScreenRenderData& data) const;
        void RenderConfirmationDialogScreen(const ConfirmationDialogScreenRenderData& data) const;

        /**
         * @brief Main render entry point.
         *
         * Executes the unified layer‑driven pipeline:
         *   1. Query LayerRegistry for ordered layers
         *   2. Render each layer according to its type
         *   3. Apply camera + parallax transform
         *   4. Render tiles, entities, overlays, and debug layers
         */
        void Update(ECS::EntityRegistry& registry,
                    ECS::ComponentManager& components,
                    float dt) override;

    private:
        Engine::Renderer* m_renderer     = nullptr;
        Engine::Camera*   m_camera       = nullptr;
        WorldGrid*        m_world        = nullptr;
        RoomGraph*        m_roomGraph   = nullptr;
        TileRenderer*     m_tileRenderer = nullptr;
        BackdropRenderer* m_backdropRenderer = nullptr;
        const Lightmap*   m_lightmap = nullptr;
    };
} // namespace Game