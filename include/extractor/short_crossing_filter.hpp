#ifndef OSRM_EXTRACTOR_SHORT_CROSSING_FILTER_HPP
#define OSRM_EXTRACTOR_SHORT_CROSSING_FILTER_HPP

#include <cstddef>
#include <cstdint>
#include <functional>
#include <queue>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace osrm::extractor
{
// Directed candidate segments. Ordinary roads are represented only by their
// entry/exit nodes, so this search cannot use them to reset its distance budget.
struct CrossingArc
{
    std::uint32_t source;
    std::uint32_t target;
    double distance;
};

// Retain the shortest directed connection from each ordinary-road entry to each
// distinct ordinary-road exit within the limit. Shape nodes and OSM way splits
// do not reset the budget. Reconstructing shortest paths avoids keeping dead-end
// spurs merely because a short out-and-back walk would fit within the limit.
inline std::vector<bool>
FilterShortCrossings(const std::vector<CrossingArc> &arcs,
                     const std::unordered_set<std::uint32_t> &entries,
                     const std::unordered_set<std::uint32_t> &exits,
                     const double limit = 50.)
{
    std::vector<bool> keep(arcs.size(), false);
    std::unordered_map<std::uint32_t, std::vector<std::size_t>> outgoing;
    for (std::size_t i = 0; i < arcs.size(); ++i)
        outgoing[arcs[i].source].push_back(i);

    using QueueItem = std::pair<double, std::uint32_t>;
    for (const auto entry : entries)
    {
        if (outgoing.find(entry) == outgoing.end())
            continue;
        std::unordered_map<std::uint32_t, double> distances{{entry, 0.}};
        std::unordered_map<std::uint32_t, std::size_t> predecessor;
        std::priority_queue<QueueItem, std::vector<QueueItem>, std::greater<QueueItem>> queue;
        queue.emplace(0., entry);
        while (!queue.empty())
        {
            const auto [distance, node] = queue.top();
            queue.pop();
            if (distance != distances.at(node))
                continue;
            if (node != entry && exits.count(node))
            {
                auto current = node;
                while (current != entry)
                {
                    const auto index = predecessor.at(current);
                    keep[index] = true;
                    current = arcs[index].source;
                }
            }
            const auto adjacent = outgoing.find(node);
            if (adjacent == outgoing.end())
                continue;
            for (const auto index : adjacent->second)
            {
                const auto &arc = arcs[index];
                const auto next_distance = distance + arc.distance;
                if (next_distance >= limit)
                    continue;
                const auto found = distances.find(arc.target);
                if (found == distances.end() || next_distance < found->second)
                {
                    distances[arc.target] = next_distance;
                    predecessor[arc.target] = index;
                    queue.emplace(next_distance, arc.target);
                }
            }
        }
    }
    return keep;
}
} // namespace osrm::extractor

#endif
