#include "Engine/Resources/Tileset.h"

/**
 * @brief Validates the tileset metadata.
 *
 * This function performs lightweight structural validation. It does not check
 * whether the texture file exists on disk — that responsibility belongs to the
 * TextureManager. The goal here is simply to ensure the metadata is internally
 * consistent before the renderer attempts to use it.
 *
 * @return true if all required fields contain valid, non-zero values.
 */
bool Tileset::IsValid() const noexcept
{
    return !texturePath.empty()
        && tileWidth  > 0
        && tileHeight > 0
        && columns    > 0
        && rows       > 0;
}
