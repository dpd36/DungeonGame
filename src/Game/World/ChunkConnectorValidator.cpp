#include "Game/World/ChunkConnectorValidator.h"

#include "Game/World/ChunkTemplate.h"
#include "Game/World/TileMetadataRegistry.h"
#include "Engine/Resources/TileMetadata.h"

#include <sstream>

namespace Game
{
    bool ChunkConnectorValidator::IsValidType(const std::string& type)
    {
        return type == "left" ||
               type == "right" ||
               type == "up" ||
             type == "down" ||
             type == "backwall";
    }

    bool ChunkConnectorValidator::IsSolidTile(const ChunkTemplate& chunk,
                                              int x,
                                              int y)
    {
        if (x < 0 || y < 0 || x >= chunk.width || y >= chunk.height)
            return true;

        for (const auto& layer : chunk.layers)
        {
            if (layer.layer != 2)
                continue;

            if (y < 0 || y >= static_cast<int>(layer.tiles.size()))
                return true;

            if (x < 0 || x >= static_cast<int>(layer.tiles[y].size()))
                return true;

            const int tileId = layer.tiles[y][x];

            if (tileId <= 0)
                return false;

            const TileMetadata* meta = TileMetadataRegistry::Get(tileId);

            if (!meta)
                return true;

            return meta->solid;
        }

        return false;
    }

    std::string ChunkConnectorValidator::ValidateMarker(
        const ChunkTemplate& chunk,
        const std::string& kind,
        const std::string& type,
        int x,
        int y)
    {
        std::ostringstream err;

        if (!IsValidType(type))
        {
            err << kind << " has invalid type '" << type
                << "'. Expected left/right/up/down/backwall.";
            return err.str();
        }

        if (x < 0 || y < 0 || x >= chunk.width || y >= chunk.height)
        {
            err << kind << " '" << type << "' is outside chunk bounds at ("
                << x << "," << y << ").";
            return err.str();
        }

        if (type == "left" && x > 1)
        {
            err << kind << " 'left' must be on/near left edge. x=" << x;
            return err.str();
        }

        if (type == "right" && x < chunk.width - 2)
        {
            err << kind << " 'right' must be on/near right edge. x=" << x;
            return err.str();
        }

        if (type == "up" && y > 1)
        {
            err << kind << " 'up' must be on/near top edge. y=" << y;
            return err.str();
        }

        if (type == "down" && y < chunk.height - 2)
        {
            err << kind << " 'down' must be on/near bottom edge. y=" << y;
            return err.str();
        }

        if (IsSolidTile(chunk, x, y))
        {
            err << kind << " '" << type << "' is blocked by a solid tile at ("
                << x << "," << y << ").";
            return err.str();
        }

        int insideX = x;
        int insideY = y;

        if (type == "left")       insideX = x + 1;
        else if (type == "right") insideX = x - 1;
        else if (type == "up")    insideY = y + 1;
        else if (type == "down")  insideY = y - 1;

        if (IsSolidTile(chunk, insideX, insideY))
        {
            err << kind << " '" << type
                << "' has blocked interior walkable space at ("
                << insideX << "," << insideY << ").";
            return err.str();
        }
        
        // Horizontal connectors must be standing on a solid support tile.
        // This allows elevated platform connectors, but rejects floating markers.
        if (type == "left" || type == "right")
        {
            const int supportY = y + 1;
        
            if (supportY >= chunk.height)
            {
                err << kind << " '" << type
                    << "' has no tile below for floor support at ("
                    << x << "," << supportY << ").";
                return err.str();
            }
        
            if (!IsSolidTile(chunk, x, supportY))
            {
                err << kind << " '" << type
                    << "' is not floor-supported below marker at ("
                    << x << "," << supportY << ").";
                return err.str();
            }
        
            if (!IsSolidTile(chunk, insideX, supportY))
            {
                err << kind << " '" << type
                    << "' is not floor-supported below interior space at ("
                    << insideX << "," << supportY << ").";
                return err.str();
            }
        }
        
        return "";
    }

    std::string ChunkConnectorValidator::Validate(const ChunkTemplate& chunk)
    {
        if (chunk.entrances.empty())
            return "Chunk has no entrances.";

        if (chunk.exits.empty())
            return "Chunk has no exits.";

        for (const auto& entrance : chunk.entrances)
        {
            std::string err = ValidateMarker(
                chunk,
                "Entrance",
                entrance.type,
                entrance.x,
                entrance.y
            );

            if (!err.empty())
                return err;
        }

        for (const auto& exit : chunk.exits)
        {
            std::string err = ValidateMarker(
                chunk,
                "Exit",
                exit.type,
                exit.x,
                exit.y
            );

            if (!err.empty())
                return err;
        }

        return "";
    }
}