#include <algorithm>
#include <chrono>
#include <cstddef>
#include <iostream>
#include <string>
#include <vector>

#include "components.h"
#include "graph.h"

namespace {

// An edge u->v is one-way when v->u is absent.
std::size_t count_one_way(const rr::Graph& g) {
    const int n = static_cast<int>(g.adj.size());
    std::size_t one_way = 0;
    for (int u = 0; u < n; ++u) {
        for (const rr::Edge& e : g.adj[u]) {
            bool reciprocal = false;
            for (const rr::Edge& back : g.adj[e.to]) {
                if (back.to == u) {
                    reciprocal = true;
                    break;
                }
            }
            if (!reciprocal) ++one_way;
        }
    }
    return one_way;
}

}  // namespace

int main(int argc, char** argv) {
    const std::string dir = (argc > 1) ? argv[1] : "data/uri";

    try {
        const auto start = std::chrono::steady_clock::now();
        const rr::Graph g = rr::load_region(dir);
        const auto stop = std::chrono::steady_clock::now();
        const double load_ms = std::chrono::duration<double, std::milli>(stop - start).count();

        std::size_t isolated = 0;
        std::size_t max_out_degree = 0;
        for (const auto& out : g.adj) {
            if (out.empty()) ++isolated;
            if (out.size() > max_out_degree) max_out_degree = out.size();
        }

        const std::size_t edges = g.edge_count();
        const std::size_t one_way = count_one_way(g);

        std::cout << dir << "\n"
                  << "  nodes             " << g.node_count() << "\n"
                  << "  edge rows read    " << g.edge_rows_read << "\n"
                  << "  edges kept        " << edges << "\n"
                  << "  duplicates merged " << g.duplicates_merged << "\n"
                  << "  one-way edges     " << one_way << " ("
                  << (edges ? 100.0 * static_cast<double>(one_way) / static_cast<double>(edges) : 0.0)
                  << "%)\n"
                  << "  max out-degree    " << max_out_degree << "\n"
                  << "  isolated nodes    " << isolated << "\n"
                  << "  load time         " << load_ms << " ms\n";

        const rr::Components comps = rr::strongly_connected_components(g);
        const std::vector<std::size_t> sizes = comps.sizes();
        const int biggest = comps.largest();
        const std::size_t reachable = sizes[biggest];
        const std::size_t stranded = g.node_count() - reachable;

        std::cout << "  components        " << comps.count << "\n"
                  << "  largest SCC       " << reachable << " ("
                  << (g.node_count() ? 100.0 * static_cast<double>(reachable) /
                                           static_cast<double>(g.node_count())
                                     : 0.0)
                  << "% of nodes)\n"
                  << "  unreachable       " << stranded << "\n";

        // Where are the stranded pockets? Print the biggest few with a
        // centroid so they can be identified on a map.
        std::vector<int> order(comps.count);
        for (int i = 0; i < comps.count; ++i) order[i] = i;
        std::sort(order.begin(), order.end(),
                  [&](int a, int b) { return sizes[a] > sizes[b]; });

        const int show = std::min(comps.count, 6);
        for (int i = 0; i < show; ++i) {
            const int c = order[i];
            const std::vector<int> members = rr::component_members(comps, c);
            double lat = 0.0, lon = 0.0;
            for (int v : members) {
                lat += g.nodes[v].lat;
                lon += g.nodes[v].lon;
            }
            lat /= static_cast<double>(members.size());
            lon /= static_cast<double>(members.size());
            std::cout << "    component " << c << ": " << members.size()
                      << " nodes, centroid " << lat << ", " << lon
                      << (c == biggest ? "  <- largest" : "") << "\n";
        }
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 1;
    }
}
