#include "RoomGraph.h"

#include "Engine/Core/Logging/Log.h"

#include <cmath>

namespace Game
{
    static int FindExitIndexByDirection(const WorldNode& node,
                                        WorldDirection direction)
    {
        for (int i = 0; i < static_cast<int>(node.exits.size()); ++i)
        {
            if (node.exits[i].direction == direction)
                return i;
        }

            return -1;
        }

        static int FindEntranceIndexByDirection(const WorldNode& node,
                    WorldDirection direction)
        {
            for (int i = 0; i < static_cast<int>(node.entrances.size()); ++i)
            {
            if (node.entrances[i].direction == direction)
                return i;
            }

            return -1;
    }

    static bool AreNodesAdjacentForDirection(const WorldNode& from,
                                             const WorldNode& to,
                                             WorldDirection direction)
    {
        const int fromLeft   = from.worldTileX;
        const int fromRight  = from.worldTileX + from.widthTiles;
        const int fromTop    = from.worldTileY;
        const int fromBottom = from.worldTileY + from.heightTiles;

        const int toLeft   = to.worldTileX;
        const int toRight  = to.worldTileX + to.widthTiles;
        const int toTop    = to.worldTileY;
        const int toBottom = to.worldTileY + to.heightTiles;

        switch (direction)
        {
            case WorldDirection::Right:
                return fromRight == toLeft;

            case WorldDirection::Left:
                return fromLeft == toRight;

            case WorldDirection::Down:
                return fromBottom == toTop;

            case WorldDirection::Up:
                return fromTop == toBottom;

            default:
                return false;
        }
    }

    void RoomGraph::Clear()
    {
        m_nodes.clear();
        m_edges.clear();
        m_nodeLookup.clear();
        m_activeNodeId = 0;
    }

    WorldDirection RoomGraph::GetOppositeDirection(WorldDirection dir)
{
    switch (dir)
    {
        case WorldDirection::Left:  return WorldDirection::Right;
        case WorldDirection::Right: return WorldDirection::Left;
        case WorldDirection::Up:    return WorldDirection::Down;
        case WorldDirection::Down:  return WorldDirection::Up;
            case WorldDirection::Backwall: return WorldDirection::Backwall;
        default:                    return WorldDirection::None;
    }
}

bool RoomGraph::AreConnectorsCompatible(const WorldConnector& from,
                                        const WorldConnector& to,
                                        WorldDirection expectedDirection,
                                        std::string& outError)
{
    if (from.direction != expectedDirection)
    {
        outError = "Source connector direction does not match requested edge direction.";
        return false;
    }

    if (to.direction != GetOppositeDirection(expectedDirection))
    {
        outError = "Target connector direction is not opposite of source connector.";
        return false;
    }

    constexpr int allowedHorizontalYDelta = 8;
    constexpr int allowedVerticalXDelta   = 2;

    if (expectedDirection == WorldDirection::Left ||
        expectedDirection == WorldDirection::Right)
    {
        if (std::abs(from.worldTileY - to.worldTileY) > allowedHorizontalYDelta)
        {
            outError = "Horizontal connector Y values do not align.";
            return false;
        }
    }

    if (expectedDirection == WorldDirection::Up ||
        expectedDirection == WorldDirection::Down)
    {
        if (std::abs(from.worldTileX - to.worldTileX) > allowedVerticalXDelta)
        {
            outError = "Vertical connector X values do not align.";
            return false;
        }
    }

    if (expectedDirection == WorldDirection::Backwall)
    {
        if (from.worldTileX != to.worldTileX ||
            from.worldTileY != to.worldTileY)
        {
            outError = "Backwall connector world coordinates do not align.";
            return false;
        }
    }

    return true;
}

    bool RoomGraph::AddNode(const WorldNode& node)
    {
        if (node.nodeId <= 0)
        {
            Log::Error("RoomGraph",
                       "Attempted to add node with invalid nodeId %d.",
                       node.nodeId);
            return false;
        }

        if (m_nodeLookup.count(node.nodeId) > 0)
        {
            Log::Error("RoomGraph",
                       "Duplicate nodeId %d.",
                       node.nodeId);
            return false;
        }

        m_nodeLookup[node.nodeId] = m_nodes.size();
        m_nodes.push_back(node);

        if (m_activeNodeId == 0)
            m_activeNodeId = node.nodeId;

        return true;
    }

    bool RoomGraph::AddConnection(int fromNodeId,
                                  int toNodeId,
                                  WorldDirection direction,
                                  int fromExitIndex,
                                  int toEntranceIndex)
    {
        const WorldNode* fromNode = GetNode(fromNodeId);
        if (!fromNode)
        {
            Log::Error("RoomGraph",
                        "Cannot connect from missing nodeId %d.",
                        fromNodeId);
            return false;
        }

        const WorldNode* toNode = GetNode(toNodeId);
        if (!toNode)
        {
            Log::Error("RoomGraph",
                        "Cannot connect to missing nodeId %d.",
                        toNodeId);
            return false;
        }

        if (fromExitIndex < 0 ||
            fromExitIndex >= static_cast<int>(fromNode->exits.size()))
        {
            Log::Error("RoomGraph",
                        "Invalid fromExitIndex %d for nodeId %d.",
                        fromExitIndex,
                        fromNodeId);
            return false;
        }

        if (toEntranceIndex < 0 ||
            toEntranceIndex >= static_cast<int>(toNode->entrances.size()))
        {
            Log::Error("RoomGraph",
                        "Invalid toEntranceIndex %d for nodeId %d.",
                        toEntranceIndex,
                        toNodeId);
            return false;
        }

        std::string connectorError;
        if (!AreConnectorsCompatible(fromNode->exits[fromExitIndex],
                toNode->entrances[toEntranceIndex],
                direction,
                connectorError))
        {
            Log::Error("RoomGraph",
                        "Cannot connect node %d to node %d: %s",
                        fromNodeId,
                        toNodeId,
                        connectorError.c_str());
            return false;
        }

        RoomGraphEdge edge{};
        edge.fromNodeId = fromNodeId;
        edge.toNodeId = toNodeId;
        edge.direction = direction;
        edge.fromExitIndex = fromExitIndex;
        edge.toEntranceIndex = toEntranceIndex;

        m_edges.push_back(edge);
        return true;
    }

    bool RoomGraph::BuildHorizontalChainFromChunks(
        const std::vector<const ChunkTemplate*>& chunks)
    {
        Clear();
    
        if (chunks.empty())
        {
            Log::Error("RoomGraph",
                       "BuildHorizontalChainFromChunks received empty chunk list.");
            return false;
        }
    
        int currentWorldTileX = 0;
        int currentWorldTileY = 0;
        int previousChunkWidth = 0;
        
        std::vector<WorldNode> placedNodes;
        
        for (int i = 0; i < static_cast<int>(chunks.size()); ++i)
        {
            const ChunkTemplate* chunk = chunks[i];
    
            if (!chunk)
            {
                Log::Error("RoomGraph",
                           "Null chunk at index %d.",
                           i);
                return false;
            }
    
            const int nodeId = i + 1;
    
            // -----------------------------------------------------------------
            // Placement must mirror GameLoader horizontal chain slot placement
            // -----------------------------------------------------------------
            if (i == 0)
            {
                currentWorldTileX = 0;
            }
            else
            {
                currentWorldTileX += previousChunkWidth;
            }
    
            WorldNode node = WorldNode::FromChunkTemplate(
                nodeId,
                *chunk,
                currentWorldTileX,
                currentWorldTileY
            );
    
            if (!AddNode(node))
                return false;
            
            placedNodes.push_back(node);
    
            previousChunkWidth = chunk->width;
        }
    
        return BuildGraphFromPlacedNodes(placedNodes);
    }

    bool RoomGraph::BuildGraphFromPlacedNodes(const std::vector<WorldNode>& nodes)
    {
        Clear();

        if (nodes.empty())
        {
            Log::Error("RoomGraph",
                    "BuildGraphFromPlacedNodes received empty node list.");
            return false;
        }

        for (const auto& node : nodes)
        {
            if (!AddNode(node))
                return false;
        }

        for (const auto& fromNode : m_nodes)
        {
            for (const auto& toNode : m_nodes)
            {
                if (fromNode.nodeId == toNode.nodeId)
                    continue;

                for (int exitIndex = 0;
                    exitIndex < static_cast<int>(fromNode.exits.size());
                    ++exitIndex)
                {
                    const auto& exit = fromNode.exits[exitIndex];

                    if (exit.direction == WorldDirection::None)
                        continue;

                    if (!AreNodesAdjacentForDirection(fromNode,
                                                    toNode,
                                                    exit.direction))
                    {
                        continue;
                    }

                    for (int entranceIndex = 0;
                        entranceIndex < static_cast<int>(toNode.entrances.size());
                        ++entranceIndex)
                    {
                        const auto& entrance = toNode.entrances[entranceIndex];

                        std::string connectorError;
                        if (!AreConnectorsCompatible(exit,
                                                    entrance,
                                                    exit.direction,
                                                    connectorError))
                        {
                            continue;
                        }

                        if (!AddConnection(fromNode.nodeId,
                                        toNode.nodeId,
                                        exit.direction,
                                        exitIndex,
                                        entranceIndex))
                        {
                            return false;
                        }
                    }
                }
            }
        }

        if (m_edges.empty())
        {
            Log::Error("RoomGraph",
                    "BuildGraphFromPlacedNodes created no room connections.");
            return false;
        }

        SetActiveNode(nodes.front().nodeId);
        return true;
    }

    WorldNode* RoomGraph::GetNode(int nodeId)
    {
        auto it = m_nodeLookup.find(nodeId);
        if (it == m_nodeLookup.end())
            return nullptr;

        return &m_nodes[it->second];
    }

    const WorldNode* RoomGraph::GetNode(int nodeId) const
    {
        auto it = m_nodeLookup.find(nodeId);
        if (it == m_nodeLookup.end())
            return nullptr;

        return &m_nodes[it->second];
    }

    bool RoomGraph::SetActiveNode(int nodeId)
    {
        if (!GetNode(nodeId))
            return false;

        m_activeNodeId = nodeId;
        return true;
    }

    WorldNode* RoomGraph::GetActiveNode()
    {
        return GetNode(m_activeNodeId);
    }

    const WorldNode* RoomGraph::GetActiveNode() const
    {
        return GetNode(m_activeNodeId);
    }
    
    WorldNode* RoomGraph::FindNodeContainingTile(int tileX, int tileY)
    {
        for (auto& node : m_nodes)
        {
            const int left   = node.worldTileX;
            const int top    = node.worldTileY;
            const int right  = node.worldTileX + node.widthTiles;
            const int bottom = node.worldTileY + node.heightTiles;
    
            if (tileX >= left && tileX < right &&
                tileY >= top  && tileY < bottom)
            {
                return &node;
            }
        }
    
        return nullptr;
    }
    
    const WorldNode* RoomGraph::FindNodeContainingTile(int tileX, int tileY) const
    {
        for (const auto& node : m_nodes)
        {
            const int left   = node.worldTileX;
            const int top    = node.worldTileY;
            const int right  = node.worldTileX + node.widthTiles;
            const int bottom = node.worldTileY + node.heightTiles;
    
            if (tileX >= left && tileX < right &&
                tileY >= top  && tileY < bottom)
            {
                return &node;
            }
        }
    
        return nullptr;
    }
    
    std::vector<RoomGraphEdge> RoomGraph::GetConnectionsFrom(int nodeId) const
    {
        std::vector<RoomGraphEdge> result;

        for (const auto& edge : m_edges)
        {
            if (edge.fromNodeId == nodeId)
                result.push_back(edge);
        }

        return result;
    }

    std::vector<RoomGraphEdge> RoomGraph::GetConnectionsTo(int nodeId) const
    {
        std::vector<RoomGraphEdge> result;

        for (const auto& edge : m_edges)
        {
            if (edge.toNodeId == nodeId)
                result.push_back(edge);
        }

        return result;
    }
}