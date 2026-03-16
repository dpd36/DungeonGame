#pragma once
#include "RendererConfig.h"

class RendererConfigLoader
{
public:
    static RendererConfig Load(const std::string& path);
};
