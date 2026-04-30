#include "Game/System/RendererSystem/RenderDeathPopupScreen.h"

#include "ECS/Systems/RendererSystem.h"
#include "Game/UI/UITextCache.h"

namespace Game
{
    void RenderDeathPopupScreenHelper(const RendererSystem& rendererSystem,
                                      const DeathPopupScreenRenderData& data)
    {
        int screenW = 0;
        int screenH = 0;
        rendererSystem.GetLogicalSize(screenW, screenH);

        rendererSystem.DrawFilledRect(SDL_Rect{ 0, 0, screenW, screenH }, data.dimColor);

        SDL_Texture* titleTex = UITextCache::Get().GetTexture(
            "death_title",
            ToFontId(UIFontPreset::Title),
            data.titleText,
            data.titleColor
        );

        if (titleTex)
            rendererSystem.DrawTextureCentered(titleTex, data.titleBounds);
    }
}
