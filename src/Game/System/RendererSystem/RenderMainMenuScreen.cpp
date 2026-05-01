#include "Game/System/RendererSystem/RenderMainMenuScreen.h"

#include "ECS/Systems/RendererSystem.h"
#include "Game/UI/UITextCache.h"

namespace Game
{
    void RenderMainMenuScreenHelper(const RendererSystem& rendererSystem,
                                    const MainMenuScreenRenderData& data)
    {
        SDL_Texture* titleTex = UITextCache::Get().GetTexture(
            "mainmenu_title",
            ToFontId(UIFontPreset::Title),
            data.titleText,
            data.titleColor
        );

        if (titleTex)
            rendererSystem.DrawTextureCentered(titleTex, data.titleBounds);
    }
}
