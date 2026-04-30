#pragma once

#include <string>

namespace Game
{
    struct ChunkTemplate;

    class ChunkConnectorValidator
    {
    public:
        static std::string Validate(const ChunkTemplate& chunk);

    private:
        static bool IsValidType(const std::string& type);
        static bool IsSolidTile(const ChunkTemplate& chunk, int x, int y);
        static std::string ValidateMarker(const ChunkTemplate& chunk,
                                          const std::string& kind,
                                          const std::string& type,
                                          int x,
                                          int y);
    };
}