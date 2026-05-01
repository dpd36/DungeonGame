#include "Game/World/ExpansionFrontier.h"

#include <limits>
#include <queue>
#include <unordered_map>

namespace Game
{
    namespace
    {
        std::unordered_map<int, int> BuildHopDistances(const RoomGraph& graph,
                                                       int activeNodeId)
        {
            std::unordered_map<int, int> hops;

            if (activeNodeId <= 0)
                return hops;

            std::queue<int> q;
            hops[activeNodeId] = 0;
            q.push(activeNodeId);

            while (!q.empty())
            {
                const int current = q.front();
                q.pop();

                const int currentHop = hops[current];

                const auto fromEdges = graph.GetConnectionsFrom(current);
                for (const auto& edge : fromEdges)
                {
                    if (hops.find(edge.toNodeId) != hops.end())
                        continue;

                    hops[edge.toNodeId] = currentHop + 1;
                    q.push(edge.toNodeId);
                }

                const auto toEdges = graph.GetConnectionsTo(current);
                for (const auto& edge : toEdges)
                {
                    if (hops.find(edge.fromNodeId) != hops.end())
                        continue;

                    hops[edge.fromNodeId] = currentHop + 1;
                    q.push(edge.fromNodeId);
                }
            }

            return hops;
        }
    }

    void ExpansionFrontier::Rebuild(const RoomGraph& graph, int activeNodeId)
    {
        m_queue = {};

        const auto hopMap = BuildHopDistances(graph, activeNodeId);

        for (const auto& node : graph.GetNodes())
        {
            const auto outEdges = graph.GetConnectionsFrom(node.nodeId);

            for (int exitIndex = 0;
                 exitIndex < static_cast<int>(node.exits.size());
                 ++exitIndex)
            {
                bool resolved = false;
                for (const auto& edge : outEdges)
                {
                    if (edge.fromExitIndex == exitIndex)
                    {
                        resolved = true;
                        break;
                    }
                }

                if (resolved)
                    continue;

                auto it = hopMap.find(node.nodeId);
                const int hops =
                    (it != hopMap.end())
                        ? it->second
                        : std::numeric_limits<int>::max() / 4;

                Entry entry;
                entry.value.nodeId = node.nodeId;
                entry.value.exitIndex = exitIndex;
                entry.value.hopsFromActive = hops;
                m_queue.push(entry);
            }
        }
    }

    int ExpansionFrontier::NearestHops() const noexcept
    {
        if (m_queue.empty())
            return std::numeric_limits<int>::max();

        return m_queue.top().value.hopsFromActive;
    }

    std::vector<FrontierExit> ExpansionFrontier::PopBatch(int count)
    {
        std::vector<FrontierExit> out;
        out.reserve(count);

        while (!m_queue.empty() && static_cast<int>(out.size()) < count)
        {
            out.push_back(m_queue.top().value);
            m_queue.pop();
        }

        return out;
    }
}