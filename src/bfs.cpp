// STUB - Nate implements this.
#include <cstddef>
#include <queue>
#include <vector>
#include "search.h"

namespace rr {

// Breadth-first search: fewest road segments, not shortest distance.
// nodes_settled counts pops (including the goal); the search stops when the
// goal is popped, matching the rule Dijkstra and A* should use.
// heap_pushes stays 0 because BFS uses a plain FIFO queue.
SearchResult bfs(const Graph& g, int start, int goal) {
    SearchResult result;

    const int n = static_cast<int>(g.node_count());
    if (start < 0 || start >= n || goal < 0 || goal >= n) return result;

    std::vector<int> parent(n, -1);  // parent[start] must be -1 for build_path
    std::vector<char> visited(n, 0);
    std::queue<int> frontier;

    visited[start] = 1;  // mark on enqueue so no node is queued twice
    frontier.push(start);

    while (!frontier.empty()) {
        const int u = frontier.front();
        frontier.pop();

        ++result.nodes_settled;
        result.settled_order.push_back(u);

        if (u == goal) {
            build_path(g, parent, goal, result);  // fills path, length, found
            return result;
        }

        for (const Edge& e : g.adj[u]) {  // directed: only roads leaving u
            if (!visited[e.to]) {
                visited[e.to] = 1;
                parent[e.to] = u;
                frontier.push(e.to);
            }
        }
    }
    return result;  // goal unreachable: found stays false
}

}  // namespace rr