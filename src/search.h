#ifndef RHODEYROUTES_SEARCH_H
#define RHODEYROUTES_SEARCH_H

#include <algorithm>
#include <cstddef>
#include <vector>

#include "graph.h"

namespace rr {

// What every search returns, so benchmarks and the demo treat BFS,
// Dijkstra, and A* identically.
struct SearchResult {
    bool found = false;
    std::vector<int> path;           // start ... goal (empty if not found)
    double path_length_m = 0.0;      // sum of edge weights along path
    std::size_t nodes_settled = 0;   // primary metric
    std::size_t heap_pushes = 0;     // Dijkstra / A* only; 0 for BFS
    std::vector<int> settled_order;  // for the demo's colored-node map
};

// Weight of edge u->v. Loader deduped, so there's at most one.
inline double edge_weight(const Graph& g, int u, int v) {
    for (const Edge& e : g.adj[u]) {
        if (e.to == v) return e.weight;
    }
    return 0.0;  // unreachable if parent[] came from a real search
}

// Fills result.path and result.path_length_m by walking parent[] back
// from goal. parent[start] must be -1. Call only when the goal was reached.
inline void build_path(const Graph& g, const std::vector<int>& parent,
                       int goal, SearchResult& result) {
    result.path.clear();
    result.path_length_m = 0.0;

    for (int v = goal; v != -1; v = parent[v]) {
        result.path.push_back(v);
        if (parent[v] != -1) result.path_length_m += edge_weight(g, parent[v], v);
    }
    std::reverse(result.path.begin(), result.path.end());  
    result.found = true;
}

SearchResult bfs(const Graph& g, int start, int goal);      
SearchResult dijkstra(const Graph& g, int start, int goal);  
SearchResult astar(const Graph& g, int start, int goal);  
SearchResult dijkstra_std(const Graph& g, int start, int goal);

}  // namespace rr

#endif  // RHODEYROUTES_SEARCH_H