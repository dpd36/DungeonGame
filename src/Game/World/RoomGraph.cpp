#include "RoomGraph.h"

#include "Engine/Core/Logging/Log.h"

namespace Game
{
    void RoomGraph::Clear()
    {
        m_nodes.clear();
        m_edges.clear();
        m_nodeLookup.clear();
        m_activeNodeId = 0;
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
        if (!GetNode(fromNodeId))
        {
            Log::Error("RoomGraph",
                       "Cannot connect from missing nodeId %d.",
                       fromNodeId);
            return false;
        }

        if (!GetNode(toNodeId))
        {
            Log::Error("RoomGraph",
                       "Cannot connect to missing nodeId %d.",
                       toNodeId);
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
    
            if (i > 0)
            {
                if (!AddConnection(
                        nodeId - 1,
                        nodeId,
                        WorldDirection::Right,
                        0,
                        0))
                {
                    return false;
                }
            }
    
            previousChunkWidth = chunk->width;
        }
    
        SetActiveNode(1);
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