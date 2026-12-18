#include <algorithm>
#include <chrono>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "components.h"
#include "graph.h"
#include "search.h"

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

int parse_node_id(const std::string& s, const char* label) {
    std::size_t pos = 0;
    int value = 0;
    try {
        value = std::stoi(s, &pos);
    } catch (const std::exception&) {
        throw std::runtime_error(std::string("invalid ") + label + " node id: \"" + s + "\"");
    }
    if (pos != s.size()) {
        throw std::runtime_error(std::string("invalid ") + label + " node id: \"" + s + "\"");
    }
    return value;
}

void print_int_list(std::ostream& out, const std::vector<int>& ids) {
    out << '[';
    for (std::size_t i = 0; i < ids.size(); ++i) {
        if (i > 0) out << ',';
        out << ids[i];
    }
    out << ']';
}

void print_algorithm(std::ostream& out, const char* name, const rr::SearchResult& r,
                     double time_us, bool trailing_comma) {
    out << "  \"" << name << "\": {"
        << "\"found\": " << (r.found ? "true" : "false") << ", "
        << "\"path\": ";
    print_int_list(out, r.path);
    out << ", \"path_length_m\": " << std::fixed << std::setprecision(6) << r.path_length_m
        << ", \"nodes_settled\": " << r.nodes_settled
        << ", \"heap_pushes\": " << r.heap_pushes
        << ", \"time_us\": " << std::fixed << std::setprecision(3) << time_us
        << ", \"settled_order\": ";
    print_int_list(out, r.settled_order);
    out << (trailing_comma ? "},\n" : "}\n");
}

int route_nodes(const std::string& dir, const std::string& start_arg,
                const std::string& goal_arg) {
    const int start_id = parse_node_id(start_arg, "start");
    const int goal_id = parse_node_id(goal_arg, "goal");
    const rr::Graph g = rr::load_region(dir);
    const int n = static_cast<int>(g.node_count());

    if (start_id < 0 || start_id >= n) {
        throw std::runtime_error("start node id out of range: " + std::to_string(start_id) +
                                 " (region has " + std::to_string(n) + " nodes)");
    }
    if (goal_id < 0 || goal_id >= n) {
        throw std::runtime_error("goal node id out of range: " + std::to_string(goal_id) +
                                 " (region has " + std::to_string(n) + " nodes)");
    }

    auto run_timed = [&](rr::SearchResult (*fn)(const rr::Graph&, int, int),
                         double& out_us) -> rr::SearchResult {
        const auto t0 = std::chrono::steady_clock::now();
        rr::SearchResult res = fn(g, start_id, goal_id);
        const auto t1 = std::chrono::steady_clock::now();
        out_us = std::chrono::duration<double, std::micro>(t1 - t0).count();
        return res;
    };

    double bfs_us = 0.0, dijkstra_us = 0.0, astar_us = 0.0;
    const rr::SearchResult bfs_res = run_timed(rr::bfs, bfs_us);
    const rr::SearchResult dijkstra_res = run_timed(rr::dijkstra, dijkstra_us);
    const rr::SearchResult astar_res = run_timed(rr::astar, astar_us);

    std::cout << "{\n"
              << "  \"start\": " << start_id << ",\n"
              << "  \"goal\": " << goal_id << ",\n";
    print_algorithm(std::cout, "bfs", bfs_res, bfs_us, true);
    print_algorithm(std::cout, "dijkstra", dijkstra_res, dijkstra_us, true);
    print_algorithm(std::cout, "astar", astar_res, astar_us, false);
    std::cout << "}\n";
    return 0;
}

void print_usage(const char* prog) {
    std::cerr << "Usage:\n"
              << "  " << prog << " [region_dir]\n"
              << "  " << prog << " <region_dir> --nodes <start_id> <goal_id>\n";
}

}  // namespace

int main(int argc, char** argv) {
    std::ios::sync_with_stdio(false);

    try {
        if (argc == 5 && std::string(argv[2]) == "--nodes") {
            return route_nodes(argv[1], argv[3], argv[4]);
        }
        if (argc > 2) {
            print_usage(argv[0]);
            return 1;
        }

        const std::string dir = (argc > 1) ? argv[1] : "data/uri";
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