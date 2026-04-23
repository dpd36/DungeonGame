#pragma once

/**
 * ============================================================================
 * @file BackdropRegistry.h
 * @brief Runtime registry for numeric backdrop stack definitions.
 *
 * OVERVIEW
 * --------
 * BackdropRegistry stores fully-loaded backdrop stack definitions keyed by
 * numeric backdropStackId.
 *
 * TextureManager owns the SDL_Texture objects. This registry only stores
 * metadata needed by BackdropRenderer.
 * ============================================================================
 */

#include <unordered_map>

#include "Engine/Resources/BackdropDefinition.h"

namespace Game
{
    class BackdropRegistry
    {
    public:
        static bool Has(int backdropStackId);
        static bool Register(const BackdropStackDefinition& def);
        static const BackdropStackDefinition& Get(int backdropStackId);

    private:
        static std::unordered_map<int, BackdropStackDefinition> registry;
    };
}