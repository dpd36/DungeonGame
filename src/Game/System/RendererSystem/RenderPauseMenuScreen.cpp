#include "Game/System/RendererSystem/RenderPauseMenuScreen.h"

#include "ECS/Systems/RendererSystem.h"
#include "Game/UI/UITextCache.h"

namespace Game
{
    void RenderPauseMenuScreenHelper(const RendererSystem& rendererSystem,
                                     const PauseMenuScreenRenderData& data)
    {
        int screenW = 0;
        int screenH = 0;
        rendererSystem.GetLogicalSize(screenW, screenH);

        rendererSystem.DrawFilledRect(SDL_Rect{ 0, 0, screenW, screenH }, data.dimColor);

        SDL_Texture* titleTex = UITextCache::Get().GetTexture(
            "pause_title",
            ToFontId(UIFontPreset::Title),
            data.titleText,
            data.titleColor
        );

        if (titleTex)
            rendererSystem.DrawTextureCentered(titleTex, data.titleBounds);
    }
}
