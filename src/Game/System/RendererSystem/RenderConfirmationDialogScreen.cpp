#include "Game/System/RendererSystem/RenderConfirmationDialogScreen.h"

#include "ECS/Systems/RendererSystem.h"
#include "Game/UI/UITextCache.h"

namespace Game
{
    void RenderConfirmationDialogScreenHelper(
        const RendererSystem& rendererSystem,
        const ConfirmationDialogScreenRenderData& data)
    {
        int screenW = 0;
        int screenH = 0;
        rendererSystem.GetLogicalSize(screenW, screenH);

        rendererSystem.DrawFilledRect(
            SDL_Rect{ 0, 0, screenW, screenH },
            SDL_Color{ 0, 0, 0, 160 }
        );

        rendererSystem.DrawFilledRect(data.dialogBounds, SDL_Color{ 40, 40, 60, 230 });
        rendererSystem.DrawRect(data.dialogBounds, SDL_Color{ 200, 200, 255, 255 });

        SDL_Texture* titleTex = UITextCache::Get().GetTexture(
            "confirm_title",
            ToFontId(UIFontPreset::Title),
            data.titleText,
            SDL_Color{ 255, 255, 255, 255 }
        );

        if (titleTex)
            rendererSystem.DrawTextureCentered(titleTex, data.titleBounds);

        SDL_Texture* messageTex = UITextCache::Get().GetTexture(
            "confirm_msg_" + data.messageText,
            ToFontId(UIFontPreset::Default),
            data.messageText,
            SDL_Color{ 220, 220, 220, 255 }
        );

        if (messageTex)
            rendererSystem.DrawTextureCentered(messageTex, data.messageBounds);
    }
}
