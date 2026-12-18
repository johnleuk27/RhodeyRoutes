"""Charts and summary table for benchmarks/results.csv.

Run from the repo root after build/bench has produced the CSV:

    python scripts/plot_results.py

Writes PNGs into benchmarks/ and prints the summary table to stdout.
"""

import os

import matplotlib

matplotlib.use("Agg")  # no display needed; we only save files

import matplotlib.pyplot as plt
import pandas as pd

RESULTS = os.path.join("benchmarks", "results.csv")
OUT_DIR = "benchmarks"

# The three-way comparison. dijkstra_std is deliberately excluded: it is the
# same algorithm as dijkstra, so it belongs only in the heap comparison.
ALGORITHMS = ["bfs", "dijkstra", "astar"]
LABELS = {
    "bfs": "BFS",
    "dijkstra": "Dijkstra",
    "astar": "A*",
    "dijkstra_std": "Dijkstra (StdHeap)",
}
COLORS = {"bfs": "tab:orange", "dijkstra": "tab:blue", "astar": "tab:green"}


def load():
    if not os.path.exists(RESULTS):
        raise SystemExit(
            f"{RESULTS} not found. Build and run the benchmark first:\n"
            "  g++ -std=c++17 -O2 -Wall -Wextra -o build/bench src/bench_main.cpp "
            "src/bfs.cpp src/dijkstra.cpp src/astar.cpp\n"
            "  ./build/bench"
        )
    df = pd.read_csv(RESULTS)
    # Region order follows node count, which is also the nesting order.
    order = df.groupby("region")["n_nodes"].first().sort_values().index.tolist()
    df["region"] = pd.Categorical(df["region"], categories=order, ordered=True)
    return df, order


def plot_settled(df):
    """Average nodes settled against graph size, log-log."""
    fig, ax = plt.subplots(figsize=(7, 5))
    for algo in ALGORITHMS:
        sub = df[df["algorithm"] == algo]
        avg = sub.groupby("n_nodes", observed=True)["nodes_settled"].mean().sort_index()
        ax.plot(avg.index, avg.values, marker="o", label=LABELS[algo], color=COLORS[algo])

    ax.set_xscale("log")
    ax.set_yscale("log")
    ax.set_xlabel("intersections in graph (n_nodes)")
    ax.set_ylabel("average nodes settled per query")
    ax.set_title("Search effort vs graph size (500 random pairs per region)")
    ax.grid(True, which="both", alpha=0.3)
    ax.legend()
    fig.tight_layout()
    path = os.path.join(OUT_DIR, "nodes_settled.png")
    fig.savefig(path, dpi=150)
    plt.close(fig)
    return path


def plot_runtime(df):
    """Average runtime against graph size."""
    fig, ax = plt.subplots(figsize=(7, 5))
    for algo in ALGORITHMS:
        sub = df[df["algorithm"] == algo]
        avg = sub.groupby("n_nodes", observed=True)["time_us"].mean().sort_index()
        ax.plot(avg.index, avg.values, marker="o", label=LABELS[algo], color=COLORS[algo])

    ax.set_xscale("log")
    ax.set_yscale("log")
    ax.set_xlabel("intersections in graph (n_nodes)")
    ax.set_ylabel("average runtime per query (microseconds)")
    ax.set_title("Runtime vs graph size (fastest of 3 runs)")
    ax.grid(True, which="both", alpha=0.3)
    ax.legend()
    fig.tight_layout()
    path = os.path.join(OUT_DIR, "runtime.png")
    fig.savefig(path, dpi=150)
    plt.close(fig)
    return path


def plot_bfs_ratio(df, order):
    """How much longer BFS routes are than the optimal route."""
    found = df[df["found"] == 1]
    bfs = found[found["algorithm"] == "bfs"].set_index(["region", "pair_id"])
    opt = found[found["algorithm"] == "dijkstra"].set_index(["region", "pair_id"])

    joined = bfs[["path_length_m"]].join(
        opt[["path_length_m"]], suffixes=("_bfs", "_opt"), how="inner"
    )
    joined = joined[joined["path_length_m_opt"] > 0]
    joined["ratio"] = joined["path_length_m_bfs"] / joined["path_length_m_opt"]

    avg = joined.groupby("region", observed=True)["ratio"].mean().reindex(order)

    fig, ax = plt.subplots(figsize=(7, 5))
    bars = ax.bar(range(len(avg)), avg.values, color="tab:orange")
    ax.axhline(1.0, color="tab:blue", linestyle="--", label="optimal (Dijkstra)")
    ax.set_xticks(range(len(avg)))
    ax.set_xticklabels(avg.index, rotation=15)
    ax.set_ylabel("BFS length / optimal length")
    ax.set_title("BFS route length relative to optimal")
    ax.legend()
    for rect, value in zip(bars, avg.values):
        ax.text(
            rect.get_x() + rect.get_width() / 2,
            value,
            f"{value:.3f}",
            ha="center",
            va="bottom",
        )
    ax.grid(True, axis="y", alpha=0.3)
    fig.tight_layout()
    path = os.path.join(OUT_DIR, "bfs_ratio.png")
    fig.savefig(path, dpi=150)
    plt.close(fig)
    return path, avg


def plot_heap_comparison(df, order):
    """Hand-written BinaryHeap vs std::priority_queue, same Dijkstra queries."""
    heaps = {"dijkstra": "BinaryHeap (hand-written)", "dijkstra_std": "StdHeap (std::priority_queue)"}
    missing = [key for key in heaps if key not in set(df["algorithm"])]
    if missing:
        print(f"\nskipping heap comparison: results.csv has no rows for {', '.join(missing)}")
        return None, None

    avg = {
        key: df[df["algorithm"] == key]
        .groupby("region", observed=True)["time_us"]
        .mean()
        .reindex(order)
        for key in heaps
    }

    x = range(len(order))
    width = 0.38
    fig, ax = plt.subplots(figsize=(7.5, 5))
    ax.bar(
        [i - width / 2 for i in x],
        avg["dijkstra"].values,
        width,
        label=heaps["dijkstra"],
        color="tab:blue",
    )
    ax.bar(
        [i + width / 2 for i in x],
        avg["dijkstra_std"].values,
        width,
        label=heaps["dijkstra_std"],
        color="tab:purple",
    )

    ax.set_xticks(list(x))
    ax.set_xticklabels(order, rotation=15)
    ax.set_yscale("log")
    ax.set_ylabel("average Dijkstra runtime per query (microseconds)")
    ax.set_title("Priority queue comparison (identical queries and pop order)")
    ax.legend()
    ax.grid(True, axis="y", which="both", alpha=0.3)
    fig.tight_layout()
    path = os.path.join(OUT_DIR, "heap_comparison.png")
    fig.savefig(path, dpi=150)
    plt.close(fig)

    ratio = avg["dijkstra_std"] / avg["dijkstra"]  # >1 means BinaryHeap is faster
    return path, (avg, ratio)


def heap_table(df, order, heap_data):
    if heap_data is None:
        return
    avg, ratio = heap_data

    print("\n=== Dijkstra heap comparison (same pairs, same pop order) ===\n")
    header = (
        f"{'region':<16}{'BinaryHeap us':>15}{'StdHeap us':>13}"
        f"{'StdHeap/Binary':>17}{'faster':>22}"
    )
    print(header)
    print("-" * len(header))
    for region in order:
        binary = avg["dijkstra"][region]
        std = avg["dijkstra_std"][region]
        faster = "BinaryHeap" if binary < std else "StdHeap"
        print(
            f"{region:<16}{binary:>15,.1f}{std:>13,.1f}"
            f"{ratio[region]:>16.2f}x{faster:>22}"
        )
    print("-" * len(header))


def summary_table(df, order, bfs_ratio):
    grouped = df.groupby(["region", "algorithm"], observed=True).agg(
        nodes=("n_nodes", "first"),
        avg_settled=("nodes_settled", "mean"),
        avg_time_us=("time_us", "mean"),
    )

    print("\n=== summary: 500 random pairs per region ===\n")
    header = (
        f"{'region':<16}{'nodes':>8}{'algorithm':>11}"
        f"{'avg settled':>14}{'avg time (us)':>15}"
    )
    print(header)
    print("-" * len(header))

    for region in order:
        for algo in ALGORITHMS:
            row = grouped.loc[(region, algo)]
            print(
                f"{region:<16}{int(row['nodes']):>8}{LABELS[algo]:>11}"
                f"{row['avg_settled']:>14,.1f}{row['avg_time_us']:>15,.1f}"
            )
        print("-" * len(header))

    print("\n=== A* speedup over Dijkstra ===\n")
    header2 = (
        f"{'region':<16}{'nodes':>8}{'settled ratio':>15}"
        f"{'time ratio':>12}{'BFS/optimal':>13}"
    )
    print(header2)
    print("-" * len(header2))
    for region in order:
        dij = grouped.loc[(region, "dijkstra")]
        ast = grouped.loc[(region, "astar")]
        settled_ratio = dij["avg_settled"] / ast["avg_settled"]
        time_ratio = dij["avg_time_us"] / ast["avg_time_us"]
        print(
            f"{region:<16}{int(dij['nodes']):>8}{settled_ratio:>14.2f}x"
            f"{time_ratio:>11.2f}x{bfs_ratio[region]:>13.3f}"
        )
    print("-" * len(header2))


def main():
    df, order = load()
    os.makedirs(OUT_DIR, exist_ok=True)

    settled_png = plot_settled(df)
    runtime_png = plot_runtime(df)
    ratio_png, bfs_ratio = plot_bfs_ratio(df, order)
    heap_png, heap_data = plot_heap_comparison(df, order)

    summary_table(df, order, bfs_ratio)
    heap_table(df, order, heap_data)

    print("\nwrote:")
    for path in (settled_png, runtime_png, ratio_png, heap_png):
        if path:
            print(f"  {path}")


if __name__ == "__main__":
    main()
