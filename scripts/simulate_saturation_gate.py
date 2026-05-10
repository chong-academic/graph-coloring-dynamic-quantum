from __future__ import annotations

import argparse
import csv
import math
import random
from functools import lru_cache
from pathlib import Path


Graph = list[set[int]]
Coloring = tuple[int, ...]


def planted_k_colorable_graph(rng: random.Random, n: int, k: int, edge_prob: float) -> tuple[Graph, Coloring]:
    planted = tuple(i % k for i in range(n))
    vertices = list(range(n))
    rng.shuffle(vertices)
    color_of = [0] * n
    for i, v in enumerate(vertices):
        color_of[v] = planted[i]
    graph = [set() for _ in range(n)]
    for i in range(n):
        for j in range(i + 1, n):
            if color_of[i] != color_of[j] and rng.random() < edge_prob:
                graph[i].add(j)
                graph[j].add(i)
    return graph, tuple(color_of)


def geometric_k_colorable_graph(rng: random.Random, n: int, k: int, radius: float) -> tuple[Graph, Coloring]:
    pts = [(rng.random(), rng.random()) for _ in range(n)]
    colors = [min(k - 1, int(x * k)) for x, _ in pts]
    graph = [set() for _ in range(n)]
    for i in range(n):
        for j in range(i + 1, n):
            if colors[i] != colors[j]:
                dx = pts[i][0] - pts[j][0]
                dy = pts[i][1] - pts[j][1]
                if math.hypot(dx, dy) <= radius:
                    graph[i].add(j)
                    graph[j].add(i)
    return graph, tuple(colors)


def erdos_filtered_graph(rng: random.Random, n: int, k: int, edge_prob: float, attempts: int = 200) -> tuple[Graph, Coloring] | None:
    for _ in range(attempts):
        graph = [set() for _ in range(n)]
        for i in range(n):
            for j in range(i + 1, n):
                if rng.random() < edge_prob:
                    graph[i].add(j)
                    graph[j].add(i)
        coloring = tuple([-1] * n)
        if extendable(tuple(tuple(sorted(nei)) for nei in graph), coloring, k):
            # Build one coloring greedily through the extendability oracle.
            state = list(coloring)
            for v in range(n):
                for c in range(k):
                    trial = list(state)
                    trial[v] = c
                    if legal_colors(graph, tuple(state), v, k) and c in legal_colors(graph, tuple(state), v, k):
                        if extendable(tuple(tuple(sorted(nei)) for nei in graph), tuple(trial), k):
                            state[v] = c
                            break
                if state[v] < 0:
                    break
            if all(c >= 0 for c in state):
                return graph, tuple(state)
    return None


def legal_colors(graph: Graph, coloring: Coloring, v: int, k: int) -> list[int]:
    used = {coloring[u] for u in graph[v] if coloring[u] >= 0}
    return [c for c in range(k) if c not in used]


def saturation_degree(graph: Graph, coloring: Coloring, v: int) -> int:
    return len({coloring[u] for u in graph[v] if coloring[u] >= 0})


def legal_actions(graph: Graph, coloring: Coloring, k: int) -> list[tuple[int, int]]:
    actions: list[tuple[int, int]] = []
    for v, c0 in enumerate(coloring):
        if c0 >= 0:
            continue
        for c in legal_colors(graph, coloring, v, k):
            actions.append((v, c))
    return actions


def saturation_actions(graph: Graph, coloring: Coloring, k: int) -> list[tuple[int, int]]:
    uncolored = [v for v, c in enumerate(coloring) if c < 0]
    if not uncolored:
        return []
    max_sat = max(saturation_degree(graph, coloring, v) for v in uncolored)
    candidates = [v for v in uncolored if saturation_degree(graph, coloring, v) == max_sat]
    # DSATUR tie-break: higher uncolored degree, but keep all tied best vertices
    max_deg = max(sum(1 for u in graph[v] if coloring[u] < 0) for v in candidates)
    tied = [v for v in candidates if sum(1 for u in graph[v] if coloring[u] < 0) == max_deg]
    return [(v, c) for v in tied for c in legal_colors(graph, coloring, v, k)]


def apply_action(coloring: Coloring, action: tuple[int, int]) -> Coloring:
    v, c = action
    out = list(coloring)
    out[v] = c
    return tuple(out)


def extendable(graph_key: tuple[tuple[int, ...], ...], coloring: Coloring, k: int) -> bool:
    graph = [set(nei) for nei in graph_key]

    @lru_cache(maxsize=None)
    def rec(state: Coloring) -> bool:
        if all(c >= 0 for c in state):
            return True
        uncolored = [v for v, c in enumerate(state) if c < 0]
        # Use DSATUR internally for the exact extension check.
        max_sat = max(saturation_degree(graph, state, v) for v in uncolored)
        candidates = [v for v in uncolored if saturation_degree(graph, state, v) == max_sat]
        v = max(candidates, key=lambda x: len(graph[x]))
        for c in legal_colors(graph, state, v, k):
            nxt = list(state)
            nxt[v] = c
            if rec(tuple(nxt)):
                return True
        return False

    return rec(coloring)


def make_partial_from_planted(
    rng: random.Random,
    planted: Coloring,
    depth: int,
    noise_swaps: int,
    graph: Graph,
    k: int,
) -> Coloring:
    n = len(planted)
    order = list(range(n))
    rng.shuffle(order)
    coloring = [-1] * n
    for v in order[:depth]:
        coloring[v] = planted[v]
    # Try a few legal recolorings to avoid only testing planted prefixes.
    for _ in range(noise_swaps):
        colored = [v for v, c in enumerate(coloring) if c >= 0]
        if not colored:
            break
        v = rng.choice(colored)
        old = coloring[v]
        coloring[v] = -1
        colors = legal_colors(graph, tuple(coloring), v, k)
        if colors:
            coloring[v] = rng.choice(colors)
        else:
            coloring[v] = old
    return tuple(coloring)


def trace_compression_to_completion(graph: Graph, coloring: Coloring, planted: Coloring, k: int) -> tuple[float, int]:
    state = coloring
    log2_compression = 0.0
    steps = 0
    while any(c < 0 for c in state):
        raw = legal_actions(graph, state, k)
        sat = saturation_actions(graph, state, k)
        if not raw or not sat:
            break
        log2_compression += math.log2(len(raw) / len(sat))
        # Follow the planted color on one of the saturation-guided vertices
        # when possible; otherwise fall back to the first saturation action.
        sat_vertices = [v for v, _ in sat]
        chosen = None
        for v in sat_vertices:
            action = (v, planted[v])
            if action in sat:
                chosen = action
                break
        if chosen is None:
            chosen = sat[0]
        state = apply_action(state, chosen)
        steps += 1
    return log2_compression, steps


def median(vals: list[float]) -> float:
    vals = sorted(vals)
    if not vals:
        return math.nan
    mid = len(vals) // 2
    return vals[mid] if len(vals) % 2 else (vals[mid - 1] + vals[mid]) / 2


def write_summary(rows: list[dict[str, float | int]], output: Path) -> None:
    lines = ["# Saturation-Guided Coloring Gate Summary", ""]
    for key in [
        "raw_actions",
        "saturation_actions",
        "raw_over_saturation",
        "raw_marked_density",
        "saturation_marked_density",
        "raw_rounds",
        "saturation_rounds",
        "round_improvement",
        "trace_log2_compression",
        "trace_steps",
    ]:
        lines.append(f"- median {key}: {median([float(r[key]) for r in rows]):.4f}")
    output.write_text("\n".join(lines) + "\n", encoding="utf-8")


def make_plot(rows: list[dict[str, float | int]], output: Path) -> None:
    import matplotlib.pyplot as plt

    xs = [float(r["raw_over_saturation"]) for r in rows]
    ys = [float(r["round_improvement"]) for r in rows]
    fig, ax = plt.subplots(figsize=(7, 4.5))
    ax.scatter(xs, ys, alpha=0.7)
    ax.set_xlabel("legal residual actions / saturation-guided actions")
    ax.set_ylabel("raw/saturation round improvement")
    ax.set_title("Saturation-guided gate for graph coloring")
    fig.tight_layout()
    output.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(output, dpi=180)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--instances", type=int, default=120)
    parser.add_argument("--n", type=int, default=18)
    parser.add_argument("--colors", type=int, default=3)
    parser.add_argument("--edge-prob", type=float, default=0.55)
    parser.add_argument("--family", choices=["planted", "geometric", "erdos"], default="planted")
    parser.add_argument("--radius", type=float, default=0.42)
    parser.add_argument("--depth-frac", type=float, default=0.55)
    parser.add_argument("--noise-swaps", type=int, default=2)
    parser.add_argument("--seed", type=int, default=20260510)
    parser.add_argument("--output", default="results/saturation_gate.csv")
    parser.add_argument("--summary", default="results/saturation_gate_summary.md")
    parser.add_argument("--figure", default="figures/saturation_gate.png")
    args = parser.parse_args()

    rng = random.Random(args.seed)
    rows: list[dict[str, float | int]] = []
    depth = int(args.n * args.depth_frac)
    for inst in range(args.instances):
        if args.family == "planted":
            graph, planted = planted_k_colorable_graph(rng, args.n, args.colors, args.edge_prob)
        elif args.family == "geometric":
            graph, planted = geometric_k_colorable_graph(rng, args.n, args.colors, args.radius)
        else:
            generated = erdos_filtered_graph(rng, args.n, args.colors, args.edge_prob)
            if generated is None:
                continue
            graph, planted = generated
        graph_key = tuple(tuple(sorted(nei)) for nei in graph)
        coloring = make_partial_from_planted(rng, planted, depth, args.noise_swaps, graph, args.colors)
        raw = legal_actions(graph, coloring, args.colors)
        sat = saturation_actions(graph, coloring, args.colors)
        if not raw or not sat:
            continue
        raw_marked = sum(1 for a in raw if extendable(graph_key, apply_action(coloring, a), args.colors))
        sat_marked = sum(1 for a in sat if extendable(graph_key, apply_action(coloring, a), args.colors))
        if raw_marked == 0 or sat_marked == 0:
            continue
        raw_rounds = math.sqrt(len(raw) / raw_marked)
        sat_rounds = math.sqrt(len(sat) / sat_marked)
        trace_log2, trace_steps = trace_compression_to_completion(graph, coloring, planted, args.colors)
        rows.append(
            {
                "instance": inst,
                "n": args.n,
                "colors": args.colors,
                "depth": depth,
                "raw_actions": len(raw),
                "saturation_actions": len(sat),
                "raw_marked": raw_marked,
                "saturation_marked": sat_marked,
                "raw_over_saturation": len(raw) / len(sat),
                "raw_marked_density": raw_marked / len(raw),
                "saturation_marked_density": sat_marked / len(sat),
                "raw_rounds": raw_rounds,
                "saturation_rounds": sat_rounds,
                "round_improvement": raw_rounds / sat_rounds if sat_rounds else 0,
                "trace_log2_compression": trace_log2,
                "trace_steps": trace_steps,
            }
        )

    out = Path(args.output)
    out.parent.mkdir(parents=True, exist_ok=True)
    with out.open("w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=list(rows[0].keys()))
        writer.writeheader()
        writer.writerows(rows)
    write_summary(rows, Path(args.summary))
    make_plot(rows, Path(args.figure))
    print(f"wrote {len(rows)} rows to {out}")


if __name__ == "__main__":
    main()
