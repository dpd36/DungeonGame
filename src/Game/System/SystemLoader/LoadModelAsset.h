#pragma once

#include <string>

#include "Engine/Resources/ModelAsset.h"

namespace Game
{
    bool LoadModelAsset(const std::string& absolutePath, ModelAsset& outModel);
}