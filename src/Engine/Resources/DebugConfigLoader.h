#pragma once

#include <nlohmann/json.hpp>
#include "Engine/Resources/DebugConfig.h"

/**
 * @class DebugConfigLoader
 * @brief Parses DebugConfig from an already-loaded JSON object.
 *
 * This loader performs NO file I/O. SystemLoader is responsible for reading
 * DebugConfig.json from disk and passing the parsed JSON into LoadFromJson().
 *
 * Responsibilities:
 *   - Validate JSON structure
 *   - Extract DebugConfig fields safely
 *   - Apply defaults when fields are missing
 *   - Report errors through DebugOverlay (channel-based logging)
 *
 * Non-responsibilities:
 *   - File I/O
 *   - Rendering
 *   - Hotkey handling
 *   - Runtime debug state
 */

namespace Game
{
    class DebugConfigLoader
    {
    public:
        DebugConfigLoader();

        /**
         * @brief Load DebugConfig from a parsed JSON object.
         * @param j Parsed JSON root.
         * @return true if parsing succeeded, false otherwise.
         */
        bool LoadFromJson(const nlohmann::json& j);

        /**
         * @brief Retrieve the parsed configuration.
         */
        DebugConfig GetConfig() const;

        /**
         * @brief Whether the last LoadFromJson() call succeeded.
         */
        bool IsValid() const;

    private:
        DebugConfig config{};
        bool valid = false;
    };
} // namespace Game