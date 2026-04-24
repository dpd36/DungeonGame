/**
 * ============================================================================
 * @file BackdropRegistry.cpp
 * @brief Implementation of runtime backdrop stack registry.
 * ============================================================================
 */

#include "Engine/Resources/BackdropRegistry.h"
#include "Engine/Core/Logging/Log.h"

#include <stdexcept>

namespace Game
{
    std::unordered_map<int, BackdropStackDefinition> BackdropRegistry::registry;

    bool BackdropRegistry::Has(int backdropStackId)
    {
        return registry.count(backdropStackId) > 0;
    }

    bool BackdropRegistry::Register(const BackdropStackDefinition& def)
    {
        if (def.id <= 0)
        {
            Log::Error("BackdropRegistry",
                       "Register: invalid backdrop stack ID %d",
                       def.id);
            return false;
        }

        if (def.layers.empty())
        {
            Log::Error("BackdropRegistry",
                       "Register: backdrop stack %d has no layers",
                       def.id);
            return false;
        }

        if (Has(def.id))
        {
            Log::Error("BackdropRegistry",
                       "Register: duplicate backdrop stack ID %d",
                       def.id);
            return false;
        }

        registry[def.id] = def;

        Log::Info("BackdropRegistry",
                  "Registered backdrop stack %d with %zu layer(s).",
                  def.id,
                  def.layers.size());

        return true;
    }

    const BackdropStackDefinition& BackdropRegistry::Get(int backdropStackId)
    {
        auto it = registry.find(backdropStackId);
        if (it == registry.end())
        {
            Log::Error("BackdropRegistry",
                       "Get: unknown backdrop stack ID %d",
                       backdropStackId);
            throw std::runtime_error("BackdropRegistry: unknown backdrop stack ID");
        }

        return it->second;
    }
}