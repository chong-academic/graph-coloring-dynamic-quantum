from __future__ import annotations

import argparse
import csv
from pathlib import Path


def graph_size(path: Path) -> tuple[int, int]:
    with path.open(encoding="utf-8") as f:
        for line in f:
            if line.startswith("p "):
                parts = line.split()
                return int(parts[2]), int(parts[3])
    raise ValueError(f"no p line in {path}")


def trace_residual_stats(path: Path) -> tuple[int, float, float]:
    with path.open(encoding="utf-8") as f:
        rows = list(csv.DictReader(f))
    residual_nodes = [float(r["active_nodes"]) for r in rows]
    if not residual_nodes:
        return 0, 0.0, 0.0
    return len(rows), min(residual_nodes), sum(residual_nodes) / len(residual_nodes)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--runs", default="results/snail_trace_runs.csv")
    parser.add_argument("--output", default="results/hardware_encoding_proxy.csv")
    args = parser.parse_args()
    root = Path.cwd()
    with (root / args.runs).open(encoding="utf-8") as f:
        runs = list(csv.DictReader(f))

    rows = []
    for run in runs:
        if run["exit_code"] not in {"0", "1", "2"}:
            continue
        n, m = graph_size(root / run["instance"])
        k = int(run["colors"])
        steps, min_res_n, avg_res_n = trace_residual_stats(root / run["trace"])
        original_binary_vars = n * k
        original_edge_penalties = m * k
        avg_residual_binary_vars = avg_res_n * k
        min_residual_binary_vars = min_res_n * k
        rows.append(
            {
                "label": run["label"],
                "n": n,
                "m": m,
                "k": k,
                "steps": steps,
                "original_binary_vars": f"{original_binary_vars:.1f}",
                "avg_residual_binary_vars": f"{avg_residual_binary_vars:.1f}",
                "min_residual_binary_vars": f"{min_residual_binary_vars:.1f}",
                "original_edge_penalty_terms": f"{original_edge_penalties:.1f}",
                "avg_residual_node_fraction": f"{(avg_res_n / n if n else 0):.4f}",
                "min_residual_node_fraction": f"{(min_res_n / n if n else 0):.4f}",
            }
        )

    out = root / args.output
    with out.open("w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)
    print(f"wrote {out}")


if __name__ == "__main__":
    main()
