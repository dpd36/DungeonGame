#include "Engine/Resources/DebugConfig.h"

// ---------------------------------------------------------
// Singleton instance
// ---------------------------------------------------------

namespace Game
{
    DebugConfig& DebugConfig::Get()
    {
        static DebugConfig instance;
        return instance;
    }

    // ---------------------------------------------------------
    // DebugConfig now has NO parsing logic.
    // All parsing is done in DebugConfigLoader.
    // ---------------------------------------------------------

} // namespace Game