#ifndef RHODEYROUTES_COMPONENTS_H
#define RHODEYROUTES_COMPONENTS_H

#include <cstddef>
#include <vector>

#include "graph.h"

namespace rr {

struct Components {
    std::vector<int> id;  // id[v] = component of v
    int count = 0;

    std::vector<std::size_t> sizes() const {
        std::vector<std::size_t> out(count, 0);
        for (int c : id) ++out[c];
        return out;
    }

    int largest() const {
        const std::vector<std::size_t> s = sizes();
        int best = 0;
        for (int c = 1; c < count; ++c) {
            if (s[c] > s[best]) best = c;
        }
        return best;
    }
};

// Tarjan's algorithm, iterative: the road graph has long chains and a
// recursive version overflows the stack well before 46k nodes.
inline Components strongly_connected_components(const Graph& g) {
    const int n = static_cast<int>(g.nodes.size());

    Components result;
    result.id.assign(n, -1);

    std::vector<int> index(n, -1);
    std::vector<int> low(n, 0);
    std::vector<char> on_stack(n, 0);
    std::vector<int> stack;               // Tarjan's node stack
    std::vector<int> call_node;           // explicit recursion: which node
    std::vector<std::size_t> call_child;  // explicit recursion: which neighbour
    int next_index = 0;

    for (int root = 0; root < n; ++root) {
        if (index[root] != -1) continue;

        index[root] = low[root] = next_index++;
        stack.push_back(root);
        on_stack[root] = 1;
        call_node.push_back(root);
        call_child.push_back(0);

        while (!call_node.empty()) {
            const std::size_t top = call_node.size() - 1;
            const int u = call_node[top];
            const std::vector<Edge>& out = g.adj[u];

            if (call_child[top] < out.size()) {
                const int v = out[call_child[top]].to;
                ++call_child[top];  // advance before any push_back below

                if (index[v] == -1) {
                    index[v] = low[v] = next_index++;
                    stack.push_back(v);
                    on_stack[v] = 1;
                    call_node.push_back(v);
                    call_child.push_back(0);
                } else if (on_stack[v]) {
                    if (index[v] < low[u]) low[u] = index[v];
                }
                continue;
            }

            // u has no neighbours left: it roots a component iff low == index.
            if (low[u] == index[u]) {
                for (;;) {
                    const int w = stack.back();
                    stack.pop_back();
                    on_stack[w] = 0;
                    result.id[w] = result.count;
                    if (w == u) break;
                }
                ++result.count;
            }

            call_node.pop_back();
            call_child.pop_back();
            if (!call_node.empty()) {
                const int parent = call_node.back();
                if (low[u] < low[parent]) low[parent] = low[u];
            }
        }
    }

    return result;
}

// Node indices belonging to one component, for sampling benchmark pairs.
inline std::vector<int> component_members(const Components& c, int component) {
    const int n = static_cast<int>(c.id.size());
    std::vector<int> members;
    for (int v = 0; v < n; ++v) {
        if (c.id[v] == component) members.push_back(v);
    }
    return members;
}

}  // namespace rr

#endif  // RHODEYROUTES_COMPONENTS_H
