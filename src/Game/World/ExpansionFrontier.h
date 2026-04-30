#pragma once

#include "Game/World/RoomGraph.h"

#include <queue>
#include <vector>

namespace Game
{
    struct FrontierExit
    {
        int nodeId = 0;
        int exitIndex = -1;
        int hopsFromActive = 0;
    };

    class ExpansionFrontier
    {
    public:
        void Rebuild(const RoomGraph& graph, int activeNodeId);

        bool IsEmpty() const noexcept { return m_queue.empty(); }
        int Size() const noexcept { return static_cast<int>(m_queue.size()); }

        int NearestHops() const noexcept;

        std::vector<FrontierExit> PopBatch(int count = 1);

    private:
        struct Entry
        {
            FrontierExit value;

            bool operator>(const Entry& other) const noexcept
            {
                if (value.hopsFromActive != other.value.hopsFromActive)
                    return value.hopsFromActive > other.value.hopsFromActive;

                if (value.nodeId != other.value.nodeId)
                    return value.nodeId > other.value.nodeId;

                return value.exitIndex > other.value.exitIndex;
            }
        };

        std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> m_queue;
    };
}