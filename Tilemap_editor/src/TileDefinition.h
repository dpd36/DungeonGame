#pragma once
#include <string>
#include "CollisionType.h"

struct TileDefinition {
    int id;
    std::string name;
    int spriteIndex;
    CollisionType collision;
    bool isAnimated;
};
