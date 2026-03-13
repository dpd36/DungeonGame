

/*Class responsiblities :

-Reading Config/DebugConfig.json

-Parsing JSON into a DebugConfig struct

-Validating fields

-Providing getters for the rest of the engine
*/

#pragma once
#include <string>

#include "Engine/Resources/DebugConfig.h"


// Forward declaration of DebugConfig so we don't over-include
struct DebugConfig;

class DebugConfigLoader
{
public:
    DebugConfigLoader();

    // Loads and validates the JSON file.
    // Returns true if successfully parsed and validated.
    bool LoadFromFile(const std::string& path);

    // Returns the parsed config (or defaults if invalid).
    DebugConfig GetConfig() const;

    // Whether the last load was valid.
    bool IsValid() const;

private:
    DebugConfig config{};
    bool valid = false;
};
