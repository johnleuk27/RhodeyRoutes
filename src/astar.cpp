#include <limits>
#include <utility>
#include <vector>

#include "haversine.h"
#include "min_heap.h"
#include "search.h"

namespace rr {

using PQ = BinaryHeap;

SearchResult astar(const Graph& g, int start, int goal) {
    SearchResult result;

    const int n = static_cast<int>(g.nodes.size());
    if (start < 0 || start >= n || goal < 0 || goal >= n) return result;

    // dist[] is the cost from start, same as Dijkstra. The heap is ordered on
    // dist + straight-line metres left to go, which is what steers the search
    // toward the goal instead of spreading out in every direction.
    std::vector<double> dist(n, std::numeric_limits<double>::infinity());
    std::vector<int> parent(n, -1);
    std::vector<char> settled(n, 0);

    const Node& goal_node = g.nodes[goal];

    PQ heap;
    dist[start] = 0.0;
    heap.push(start, haversine_m(g.nodes[start], goal_node));
    ++result.heap_pushes;

    while (!heap.empty()) {
        const std::pair<int, double> top = heap.pop();
        const int u = top.first;

        // Lazy deletion, exactly as in Dijkstra: the heap has no decrease-key,
        // so an improved node was pushed again and the old entry is stale.
        if (settled[u]) continue;
        settled[u] = 1;
        ++result.nodes_settled;
        result.settled_order.push_back(u);

        // Stop when the goal is SETTLED, not when it is first discovered.
        // Safe to settle a node once and never revisit it because the
        // heuristic is consistent: haversine_m(u, goal) is never more than
        // the weight of u->v plus haversine_m(v, goal).
        if (u == goal) {
            build_path(g, parent, goal, result);
            return result;
        }

        for (const Edge& e : g.adj[u]) {
            const double through_u = dist[u] + e.weight;
            if (through_u < dist[e.to]) {
                dist[e.to] = through_u;
                parent[e.to] = u;
                heap.push(e.to, through_u + haversine_m(g.nodes[e.to], goal_node));
                ++result.heap_pushes;
            }
        }
    }

    return result;  // goal unreachable: found stays false
}

}  // namespace rr
