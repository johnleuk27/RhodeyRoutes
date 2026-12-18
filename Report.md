Rhodey Routes: Comparing BFS, Dijkstra, and A* on Rhode Island's Road Network
1. Project Overview

Team Members

[Nate, nate_fernandes@uri.edu]

[John, john.leuk@uri.edu]

TA or Instructor Consultation

[Ta Samir, 10 28 2026, 11:48 am ]

GitHub Repository

https://github.com/johnleuk27/RhodeyRoutes

2. Problem

Finding the shortest route between two places is something people rely on every time they ask a maps app for directions. Behind each request, a routing algorithm searches a road network, where intersections are vertices and road segments are edges. The choice of algorithm decides how much of the map must be examined before an answer is found, and for apps serving millions of users over networks with millions of intersections, that choice matters.

The textbook analysis of the classic approaches describes worst-case behavior, but it does not show how much they differ on real data. Dijkstra's algorithm and A* have the same worst-case time complexity, so on paper A* offers no advantage. In practice, A*'s benefit depends on the quality of its heuristic and on the structure of the map. The only way to know how much a heuristic helps is to measure it. This project asks: on a real road network, how much work does each algorithm do, and how much does a good heuristic actually save?

The project compares three foundational algorithms:

Breadth-first search (BFS) is fast and simple, but it ignores road lengths, so it finds the route with the fewest road segments rather than the shortest distance.
Dijkstra's algorithm always finds the true shortest route, but it explores outward in every direction, visiting many intersections that lead away from the destination.
A* adds a straight-line estimate of the remaining distance to steer the search toward the destination while still guaranteeing the shortest route.

The intended users are students and instructors studying graph search, and anyone who wants to see how routing algorithms behave on a real map. The program loads real OpenStreetMap road data for Rhode Island, lets a user pick a start and a destination, runs the three algorithms on the same pair, and reports the route, its length, the running time, and the number of intersections each algorithm explored. A map view colors the explored intersections for each algorithm, so the difference in search effort is visible, not only numeric.

Rhode Island is a good testbed. It is small enough to load fully into memory, but it has dense urban areas, sparse rural areas, and bridge chokepoints (Jamestown, Newport, and Mt. Hope) that stress a straight-line heuristic.

3. Design
3.1 Data

Road networks come from OpenStreetMap, exported with OSMnx into two CSV files per region: nodes.csv (id, latitude, longitude) and edges.csv (from, to, length in meters). Node ids are renumbered 0 to n-1, one-way streets appear as a single directed edge, and only the largest strongly connected component is kept, so every random start and goal pair has a route. Block Island is dropped by this step because it has no road connection to the mainland. We use four regions of increasing size:

Region	Intersections	Road segments (after merging duplicates)
URI campus	154	371
South Kingstown	1,735	3,966
Washington County	8,008	18,974
All of Rhode Island	46,669	117,736
3.2 Graph

The network is stored as a directed weighted graph in an adjacency list: adj[u] holds only the roads that actually leave intersection u, each with its destination and length in meters. The loader validates every row (column counts, id ranges, non-negative lengths, row order matching node index) and reports the file and row number on any error. If the same pair of intersections appears in more than one row, the shorter edge is kept.

3.3 Core data structure: binary min-heap

Dijkstra's algorithm and A* must repeatedly select the unexplored intersection with the smallest priority. A list would need a scan of every candidate each time, which is too slow with tens of thousands of intersections. We implemented a binary min-heap (BinaryHeap) that stores (priority, node) pairs in one array shaped like a tree:

the children of index i are at 2i+1 and 2i+2, and the parent is at (i-1)/2;
the invariant is that no entry is smaller than its parent, so the minimum is always at index 0.

The key operations are:

push(node, priority) appends the entry and swaps it upward while it is smaller than its parent (sift up).
pop() removes the root, moves the last entry into the root slot, and swaps it downward with its smaller child until the invariant holds again (sift down).
empty() and size() are constant time.

The heap has no decrease-key operation. When a search finds a shorter route to a node that is already in the heap, it pushes a second entry for that node, and the older, worse entry is skipped when it eventually pops (lazy deletion). Entries are compared as (priority, node) pairs, so equal priorities leave the heap in node-index order. This makes every run reproducible and matches our baseline heap, StdHeap, a thin wrapper over std::priority_queue that is used as the comparison point in the evaluation and as a reference when testing.

3.4 Algorithms

All three algorithms return the same result record: whether a route was found, the route, its length in meters, the number of intersections settled, the number of heap pushes, and the order in which intersections were settled (used for the map visualization).

BFS uses a plain first-in, first-out queue. A node is marked visited when it is queued, not when it is removed, so no node is queued twice. A parent array records which node discovered each node, and the route is rebuilt backward from the goal. BFS minimizes the number of road segments; after it finishes, the real lengths along its route are added up so the result can be compared with the optimum.

Dijkstra and A* share one implementation, parameterized by the heap type and by the heuristic (zero for Dijkstra):

dist[start] = 0;  push(start, h(start))
while heap is not empty:
    u = pop()
    if settled[u]: continue            // stale duplicate entry
    settled[u] = true
    if u == goal: build path and return
    for each road u -> v with length w:
        if dist[u] + w < dist[v]:
            dist[v] = dist[u] + w;  parent[v] = u
            push(v, dist[v] + h(v))

For Dijkstra the priority is the distance traveled so far. For A* it is the distance traveled plus h(v), the great-circle (haversine) distance from v to the goal. The search stops when the goal is settled, not when it is first discovered, because a cheaper route to it may still be waiting in the heap.

The straight-line heuristic is admissible because the shortest possible trip between two points is a straight line, so it never overestimates the remaining road distance. It is also consistent: the estimate at u is never more than the length of a road from u to v plus the estimate at v. Consistency means a settled node never needs to be reopened, so each intersection is settled at most once, and the route A* returns is optimal. Because the two algorithms share a single loop, any difference between them comes only from the heuristic, and any difference between heaps comes only from the heap.

3.5 Demo

An interactive web demo shows the road network, lets the user click a start and a destination (or choose a named route such as Cranston to Providence), switch between the four regions, and run the three algorithms on the same pair. It shows the route cards with distance and statistics, the explored intersections in a different color per algorithm (with an option to view the three maps side by side), and a live bar chart of intersections explored. To run in a browser, the demo re-implements the same algorithms in JavaScript. The C++ program is the reference implementation and the source of all reported timings.