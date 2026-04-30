#pragma once

/**
 * ============================================================================
 * @file RoomGraph.h
 * @brief Runtime graph of connected world room nodes.
 * ============================================================================
 */

#include "Game/World/WorldNode.h"

#include <optional>
#include <unordered_map>
#include <vector>

namespace Game
{
    struct RoomGraphEdge
    {
        int fromNodeId = 0;
        int toNodeId = 0;

        WorldDirection direction = WorldDirection::None;

        int fromExitIndex = -1;
        int toEntranceIndex = -1;
    };

    class RoomGraph
    {
    public:
        void Clear();

        bool AddNode(const WorldNode& node);

        bool AddConnection(int fromNodeId,
                           int toNodeId,
                           WorldDirection direction,
                           int fromExitIndex,
                           int toEntranceIndex);

        bool BuildHorizontalChainFromChunks(
                            const std::vector<const ChunkTemplate*>& chunks);

        bool BuildGraphFromPlacedNodes(const std::vector<WorldNode>& nodes);

        WorldNode* GetNode(int nodeId);
        const WorldNode* GetNode(int nodeId) const;

        const std::vector<WorldNode>& GetNodes() const { return m_nodes; }
        const std::vector<RoomGraphEdge>& GetEdges() const { return m_edges; }

        bool SetActiveNode(int nodeId);
        int GetActiveNodeId() const { return m_activeNodeId; }

        WorldNode* GetActiveNode();
        const WorldNode* GetActiveNode() const;
        
        WorldNode* FindNodeContainingTile(int tileX, int tileY);
        const WorldNode* FindNodeContainingTile(int tileX, int tileY) const;
        
        std::vector<RoomGraphEdge> GetConnectionsFrom(int nodeId) const;
        std::vector<RoomGraphEdge> GetConnectionsTo(int nodeId) const;

        bool IsEmpty() const { return m_nodes.empty(); }

    private:
        static WorldDirection GetOppositeDirection(WorldDirection dir);
    
        static bool AreConnectorsCompatible(const WorldConnector& from,
                                            const WorldConnector& to,
                                            WorldDirection expectedDirection,
                                            std::string& outError);
    
    private:
        std::vector<WorldNode> m_nodes;
        std::vector<RoomGraphEdge> m_edges;

        std::unordered_map<int, std::size_t> m_nodeLookup;

        int m_activeNodeId = 0;
    };
}