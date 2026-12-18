#include <limits>
#include <utility>
#include <vector>

#include "min_heap.h"
#include "search.h"
#include "std_heap.h"

namespace rr {
namespace {  // internal: only this file can see dijkstra_impl

// The algorithm, written once. PQ is whichever heap the caller picks.
template <class PQ>
SearchResult dijkstra_impl(const Graph& g, int start, int goal) {
    SearchResult result;

    const int n = static_cast<int>(g.nodes.size());
    if (start < 0 || start >= n || goal < 0 || goal >= n) return result;

    std::vector<double> dist(n, std::numeric_limits<double>::infinity());
    std::vector<int> parent(n, -1);
    std::vector<char> settled(n, 0);

    PQ heap;  // ← the only line that depends on which heap
    dist[start] = 0.0;
    heap.push(start, 0.0);
    ++result.heap_pushes;

    while (!heap.empty()) {
        const std::pair<int, double> top = heap.pop();
        const int u = top.first;

        // The heap has no decrease-key, so improved nodes were pushed again and
        // the old entries are still in there. The first pop of u is the real
        // one; later ones are stale.
        if (settled[u]) continue;
        settled[u] = 1;
        ++result.nodes_settled;
        result.settled_order.push_back(u);

        // Stop when the goal is SETTLED, not when it is first discovered: a
        // cheaper route to it may still be sitting in the heap.
        if (u == goal) {
            build_path(g, parent, goal, result);
            return result;
        }

        for (const Edge& e : g.adj[u]) {
            const double through_u = dist[u] + e.weight;
            if (through_u < dist[e.to]) {
                dist[e.to] = through_u;
                parent[e.to] = u;
                heap.push(e.to, through_u);
                ++result.heap_pushes;
            }
        }
    }

    return result;  // goal unreachable: found stays false
}

}  // namespace

// The real Dijkstra: Nate's hand-written binary heap.
SearchResult dijkstra(const Graph& g, int start, int goal) {
    return dijkstra_impl<BinaryHeap>(g, start, goal);
}

// Same algorithm on std::priority_queue (via StdHeap). Heap benchmark only.
SearchResult dijkstra_std(const Graph& g, int start, int goal) {
    return dijkstra_impl<StdHeap>(g, start, goal);
}

}  // namespace rr