#include "Game/System/RendererSystem/RenderSaveLoadScreen.h"

#include "ECS/Systems/RendererSystem.h"
#include "Game/UI/UITextCache.h"

#include <algorithm>

namespace Game
{
    void RenderSaveLoadScreenHelper(const RendererSystem& rendererSystem,
                                    const SaveLoadScreenRenderData& data)
    {
        int screenW = 0;
        int screenH = 0;
        rendererSystem.GetLogicalSize(screenW, screenH);

        rendererSystem.DrawFilledRect(SDL_Rect{ 0, 0, screenW, screenH }, data.backdropColor);

        SDL_Texture* titleTex = UITextCache::Get().GetTexture(
            "saveload_title",
            ToFontId(UIFontPreset::Title),
            data.titleText,
            SDL_Color{ 220, 220, 220, 255 }
        );

        if (titleTex)
            rendererSystem.DrawTextureCentered(titleTex, data.titleBounds);

        rendererSystem.DrawRect(data.listBounds, SDL_Color{ 120, 120, 150, 255 });

        const int rowH = 38;
        if (data.saveFiles.empty())
        {
            rendererSystem.DrawTextCentered(
                "default",
                "No saves found. Press Save to create one.",
                SDL_Rect{ data.listBounds.x, data.listBounds.y + 100, data.listBounds.w, rowH },
                SDL_Color{ 180, 180, 190, 255 }
            );
            return;
        }

        const int visibleRows = std::min(static_cast<int>(data.saveFiles.size()), data.maxVisibleRows);
        for (int i = 0; i < visibleRows; ++i)
        {
            SDL_Rect row{ data.listBounds.x + 8, data.listBounds.y + 8 + i * rowH, data.listBounds.w - 16, rowH - 4 };
            const bool selected = (i == data.selectedIndex);

            rendererSystem.DrawFilledRect(
                row,
                selected ? SDL_Color{ 70, 95, 140, 255 } : SDL_Color{ 36, 36, 54, 255 }
            );
            rendererSystem.DrawRect(row, SDL_Color{ 110, 110, 140, 255 });
            rendererSystem.DrawTextCentered("default", data.saveFiles[i], row, SDL_Color{ 220, 220, 220, 255 });
        }
    }
}
