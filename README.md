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
| `uri` (campus) | 154 | 382 |
| `southkingstown` (town) | 1,735 | 4,074 |
| `washington` (county) | 8,008 | 19,508 |
| `ri` (whole state) | 46,669 | 119,515 |

Three things a loader has to handle:

- Node IDs are contiguous and zero-indexed (`0..N-1`), so they can be used directly as vector
  indices without a hash map.
- The graph is **directed**. Most segments appear as two rows, one per direction, but roughly 3%
  are one-way and appear once. Load each row as `u → v` only.
- Duplicate `u,v` rows exist. Keep the minimum length.

## Building and running

Not yet implemented — no build system or sources are committed yet. This section will cover
compiling the project and running a single route query and the benchmark suite.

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
