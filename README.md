# RhodeyRoutes

A route planner built on real Rhode Island OpenStreetMap data, written in C++ for a data
structures course. It implements and compares three graph search algorithms on the same road
network: breadth-first search, which ignores road lengths and so finds the route with the fewest
intersections rather than the shortest one; Dijkstra's algorithm, which finds the true shortest
path but explores outward in every direction; and A\*, which uses straight-line distance to the
destination to steer its search toward the goal while still returning an optimal route. The core
data structure is a hand-written binary heap priority queue, which lets Dijkstra and A\* pull the
next-closest intersection in O(log n) instead of scanning every vertex. Dijkstra and A\* share the
same worst-case complexity, so A\*'s real advantage can only be shown empirically — the point of
the project is to measure how much work each algorithm actually does on a real map.

## Repo layout

```
src/         C++ sources: graph loader, binary heap, search algorithms
scripts/     Python: OpenStreetMap export, visualization
data/        Road network CSVs, one directory per region
benchmarks/  Benchmark output
```

## Data format

Each region is a directory under `data/` holding two CSV files:

- `nodes.csv` — `id,lat,lon`, one row per intersection
- `edges.csv` — `u,v,length`, one row per directed road segment, `length` in meters

The four regions are nested, each a subset of the next, which gives a scale ladder for
benchmarking:

| Region | Nodes | Edge rows |
|---|---|---|
| `uri` (1.5 km around campus) | 154 | 382 |
| `southkingstown` (town) | 1,735 | 4,074 |
| `washington` (county) | 8,008 | 19,508 |
| `ri` (whole state) | 46,669 | 119,515 |

Things a loader has to handle:

- Node IDs are contiguous and zero-indexed (`0..N-1`), and rows arrive in id order, so the row
  index is the node index — no hash map needed.
- The graph is **directed**. Most segments appear as two rows, one per direction, but about 6% of
  edges statewide are one-way and appear once. Load each row as `u → v` only.
- Duplicate `u,v` rows exist. Keep the minimum length. There are 1,779 of them in `ri`.

Connectivity: every region is a single strongly connected component, so every node can reach every
other node and any benchmark pair is routable. That is deliberate — the export calls
`ox.truncate.largest_component(G, strongly=True)`. The side effect is that disconnected road
networks are dropped: Block Island is absent from both `washington` and `ri` (the minimum latitude
in the data is 41.3057, north of the island), so the node counts do not cover every road in the
state.

## Data provenance

- **Source:** OpenStreetMap, © OpenStreetMap contributors, available under the
  [Open Database License (ODbL)](https://www.openstreetmap.org/copyright).
- **Downloaded:** December 14, 2026
- **Tool:** OSMnx 2.2.0 (`network_type="drive"`)

OpenStreetMap is edited continuously, so a fresh export will not match these CSVs exactly. The
node and edge counts above describe the December 14, 2026 snapshot.

`scripts/export_osm.py` is the export that produced them. It is a **Google Colab notebook export,
kept for provenance rather than for reuse** — it imports `google.colab`, mounts Google Drive, and
writes to a hardcoded Drive path, so running it with `python` will fail. Reproducing the export
means running it as a Colab notebook.

Region extents, which matter when interpreting results:

- `uri` is a 1.5 km radius around a point on campus (`graph_from_point`), not a campus boundary
- `southkingstown`, `washington`, and `ri` are place polygons (`graph_from_place`)
- `ri` is clipped at the state line, so routes that would really detour through Massachusetts or
  Connecticut are not available

## Building and running

The graph and component code is header-only; the search algorithms are separate translation
units, so all four sources are compiled together. From the repo root:

```sh
mkdir -p build
g++ -std=c++17 -O2 -Wall -Wextra -o build/rr src/main.cpp src/bfs.cpp src/dijkstra.cpp src/astar.cpp
./build/rr data/uri
```

On Windows with MinGW (PowerShell or Command Prompt):

```bat
mkdir build
g++ -std=c++17 -O2 -Wall -Wextra -o build\rr.exe src\main.cpp src\bfs.cpp src\dijkstra.cpp src\astar.cpp
build\rr.exe data\uri
```

The argument is a region directory under `data/`, defaulting to `data/uri`. Paths are resolved
relative to the working directory, so run it from the repo root. It prints graph statistics and
connectivity for that region.

### Benchmark

`src/bench_main.cpp` is a second program that runs all three algorithms over 500 random
start/goal pairs per region and writes `benchmarks/results.csv`. It uses a fixed seed, so the
pairs are identical on every run and for every algorithm.

```sh
g++ -std=c++17 -O2 -Wall -Wextra -o build/bench src/bench_main.cpp src/bfs.cpp src/dijkstra.cpp src/astar.cpp
./build/bench
python scripts/plot_results.py
```

On Windows with MinGW:

```bat
g++ -std=c++17 -O2 -Wall -Wextra -o build\bench.exe src\bench_main.cpp src\bfs.cpp src\dijkstra.cpp src\astar.cpp
build\bench.exe
python scripts\plot_results.py
```

`build/bench` also checks every pair for correctness — Dijkstra and A\* must agree on path
length, BFS must never beat the optimal route, and every pair must be routable — and exits
non-zero if any check fails. `scripts/plot_results.py` needs `pandas` and `matplotlib`, and
writes the charts plus a summary table into `benchmarks/`.

## Status

- [x] Repo structure
- [x] OSM data exported for all four regions
- [x] Data folder layout flattened to `data/<region>/`
- [ ] `scripts/export_osm.py` — export script used to generate the CSVs
- [ ] Graph loader
- [ ] BFS
- [ ] Binary heap priority queue (tested standalone)
- [ ] Dijkstra's algorithm
- [ ] A\* search (haversine heuristic in meters, must never overestimate)
- [ ] Benchmark harness: nodes settled, heap pushes, path length, runtime
- [ ] Binary heap vs `std::priority_queue` comparison
- [ ] Visualization for the demo
- [ ] Write-up

## Team

- John Leuk — john.leuk@uri.edu
- Nathan Fernandes — nate_fernandes@uri.edu
