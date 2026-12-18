// Random-pairs benchmark: runs BFS, Dijkstra, and A* over the same randomly
// chosen start/goal pairs in each region and writes one CSV row per
// (region, pair, algorithm) to benchmarks/results.csv.
//
// Build:
//   g++ -std=c++17 -O2 -Wall -Wextra -o build/bench src/bench_main.cpp
//       src/bfs.cpp src/dijkstra.cpp src/astar.cpp

#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <limits>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "haversine.h"
#include "search.h"

namespace {

constexpr int kPairsPerRegion = 500;
constexpr int kRepeats = 3;          // keep the fastest, to cut timing noise
constexpr unsigned kSeed = 20261217; // fixed, so runs are reproducible

using SearchFn = rr::SearchResult (*)(const rr::Graph&, int, int);

struct Algorithm {
    const char* name;
    SearchFn run;
};

// Same pairs for every algorithm, so comparisons are like-for-like.
std::vector<std::pair<int, int>> make_pairs(int n) {
    std::mt19937 rng(kSeed);
    std::uniform_int_distribution<int> pick(0, n - 1);

    std::vector<std::pair<int, int>> pairs;
    pairs.reserve(kPairsPerRegion);
    while (static_cast<int>(pairs.size()) < kPairsPerRegion) {
        const int start = pick(rng);
        const int goal = pick(rng);
        if (start != goal) pairs.emplace_back(start, goal);
    }
    return pairs;
}

// Fastest of kRepeats runs, in microseconds. The result is identical every
// time, so keeping the last one is fine.
double time_fastest(SearchFn fn, const rr::Graph& g, int start, int goal,
                    rr::SearchResult& out) {
    double best_us = std::numeric_limits<double>::infinity();
    for (int rep = 0; rep < kRepeats; ++rep) {
        const auto t0 = std::chrono::steady_clock::now();
        out = fn(g, start, goal);
        const auto t1 = std::chrono::steady_clock::now();
        const double us = std::chrono::duration<double, std::micro>(t1 - t0).count();
        if (us < best_us) best_us = us;
    }
    return best_us;
}

}  // namespace

int main() {
    const char* regions[] = {"uri", "southkingstown", "washington", "ri"};

    // Order matters: the checks below index these by position.
    const Algorithm algorithms[] = {
        {"bfs", &rr::bfs},
        {"dijkstra", &rr::dijkstra},          // hand-written BinaryHeap
        {"astar", &rr::astar},
        {"dijkstra_std", &rr::dijkstra_std},  // same algorithm on StdHeap
    };
    constexpr int kAlgorithms = static_cast<int>(sizeof(algorithms) / sizeof(algorithms[0]));

    std::ofstream csv("benchmarks/results.csv");
    if (!csv) {
        std::fprintf(stderr, "error: cannot write benchmarks/results.csv"
                             " (run from the repo root)\n");
        return 1;
    }
    csv << "region,n_nodes,pair_id,start,goal,algorithm,found,path_length_m,path_nodes,"
           "nodes_settled,heap_pushes,time_us,straight_line_m\n";

    int length_mismatches = 0;  // dijkstra vs astar
    int bfs_shorter = 0;        // bfs below optimal: impossible
    int not_found = 0;          // every region is one SCC, so all must resolve
    int heap_divergence = 0;    // the two heaps must pop in the same order
    std::vector<std::string> failures;

    for (const char* region : regions) {
        const std::string dir = std::string("data/") + region;
        rr::Graph g;
        try {
            g = rr::load_region(dir);
        } catch (const std::exception& e) {
            std::fprintf(stderr, "error: %s\n", e.what());
            return 1;
        }
        const int n = static_cast<int>(g.node_count());
        const std::vector<std::pair<int, int>> pairs = make_pairs(n);

        std::fprintf(stderr, "%-16s %6d nodes, %d pairs ... ", region, n,
                     static_cast<int>(pairs.size()));
        std::fflush(stderr);

        for (std::size_t i = 0; i < pairs.size(); ++i) {
            const int start = pairs[i].first;
            const int goal = pairs[i].second;
            const double straight_m = rr::haversine_m(g.nodes[start], g.nodes[goal]);

            rr::SearchResult results[kAlgorithms];
            double micros[kAlgorithms];
            for (int a = 0; a < kAlgorithms; ++a) {
                micros[a] = time_fastest(algorithms[a].run, g, start, goal, results[a]);

                const rr::SearchResult& r = results[a];
                char line[512];
                std::snprintf(line, sizeof(line),
                              "%s,%d,%zu,%d,%d,%s,%d,%.6f,%zu,%zu,%zu,%.3f,%.6f\n", region, n, i,
                              start, goal, algorithms[a].name, r.found ? 1 : 0, r.path_length_m,
                              r.path.size(), r.nodes_settled, r.heap_pushes, micros[a], straight_m);
                csv << line;
            }

            const rr::SearchResult& bfs_r = results[0];
            const rr::SearchResult& dij_r = results[1];
            const rr::SearchResult& ast_r = results[2];
            const rr::SearchResult& std_r = results[3];

            for (int a = 0; a < kAlgorithms; ++a) {
                if (!results[a].found) {
                    ++not_found;
                    char msg[256];
                    std::snprintf(msg, sizeof(msg), "%s pair %zu (%d -> %d): %s found nothing",
                                  region, i, start, goal, algorithms[a].name);
                    failures.emplace_back(msg);
                }
            }

            if (dij_r.found && ast_r.found &&
                std::fabs(dij_r.path_length_m - ast_r.path_length_m) > 1e-6) {
                ++length_mismatches;
                char msg[256];
                std::snprintf(msg, sizeof(msg),
                              "%s pair %zu (%d -> %d): dijkstra %.6f m vs astar %.6f m"
                              " (delta %.9f)",
                              region, i, start, goal, dij_r.path_length_m, ast_r.path_length_m,
                              std::fabs(dij_r.path_length_m - ast_r.path_length_m));
                failures.emplace_back(msg);
            }

            // Both heaps break ties on the lower node index and run the same
            // templated search, so they must pop in exactly the same order.
            // Any difference here means the two heaps are not equivalent.
            if (dij_r.nodes_settled != std_r.nodes_settled ||
                dij_r.heap_pushes != std_r.heap_pushes ||
                std::fabs(dij_r.path_length_m - std_r.path_length_m) > 1e-6) {
                ++heap_divergence;
                char msg[320];
                std::snprintf(msg, sizeof(msg),
                              "%s pair %zu (%d -> %d): BinaryHeap settled %zu/pushes %zu/%.6f m"
                              " vs StdHeap settled %zu/pushes %zu/%.6f m",
                              region, i, start, goal, dij_r.nodes_settled, dij_r.heap_pushes,
                              dij_r.path_length_m, std_r.nodes_settled, std_r.heap_pushes,
                              std_r.path_length_m);
                failures.emplace_back(msg);
            }

            if (bfs_r.found && dij_r.found && bfs_r.path_length_m < dij_r.path_length_m - 1e-6) {
                ++bfs_shorter;
                char msg[256];
                std::snprintf(msg, sizeof(msg),
                              "%s pair %zu (%d -> %d): bfs %.6f m is shorter than optimal %.6f m",
                              region, i, start, goal, bfs_r.path_length_m, dij_r.path_length_m);
                failures.emplace_back(msg);
            }
        }
        std::fprintf(stderr, "done\n");
    }

    csv.close();

    std::printf("\n=== correctness checks (all regions, %d pairs each) ===\n", kPairsPerRegion);
    std::printf("  dijkstra vs astar length mismatches : %d\n", length_mismatches);
    std::printf("  bfs shorter than optimal            : %d\n", bfs_shorter);
    std::printf("  results with found == false         : %d\n", not_found);
    std::printf("  BinaryHeap vs StdHeap divergence    : %d\n", heap_divergence);

    if (failures.empty()) {
        std::printf("  all checks passed\n");
    } else {
        std::printf("\n  %zu failing pair(s):\n", failures.size());
        const std::size_t show = failures.size() < 40 ? failures.size() : 40;
        for (std::size_t i = 0; i < show; ++i) std::printf("    %s\n", failures[i].c_str());
        if (show < failures.size()) {
            std::printf("    ... and %zu more\n", failures.size() - show);
        }
    }

    std::printf("\nwrote benchmarks/results.csv\n");
    return failures.empty() ? 0 : 1;
}
