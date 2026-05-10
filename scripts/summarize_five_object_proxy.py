from __future__ import annotations

import argparse
import csv
import math
from pathlib import Path


def log2_sum(values: list[float]) -> float:
    if not values:
        return 0.0
    m = max(values)
    if m == float("-inf"):
        return m
    return m + math.log2(sum(2 ** (v - m) for v in values))


def safe_log2(x: float) -> float:
    return math.log2(max(x, 1.0))


def read_trace(path: Path) -> list[dict[str, str]]:
    with path.open(encoding="utf-8") as f:
        return list(csv.DictReader(f))


def summarize_trace(trace: Path, n: int, k: int) -> dict[str, float | int | str]:
    rows = read_trace(trace)
    active_actions = [float(r["active_actions"]) for r in rows]
    dsatur_actions = [float(r["dsatur_actions"]) for r in rows]
    dsatur_plus_ties = [float(r["dsatur_plus_ties"]) for r in rows]
    active_nodes = [float(r["active_nodes"]) for r in rows]
    next_actions = active_actions[1:] + [active_actions[-1] if active_actions else 1.0]
    back_delta = []
    clause_delta = []
    for i, r in enumerate(rows):
        if i + 1 < len(rows):
            next_r = rows[i + 1]
            back_delta.append(max(0.0, float(next_r["nb_back_before"]) - float(r["nb_back_before"])))
            clause_delta.append(max(0.0, float(next_r["nb_clauses_before"]) - float(r["nb_clauses_before"])))
        else:
            back_delta.append(0.0)
            clause_delta.append(0.0)

    static_log2 = n * safe_log2(k)
    global_grover_log2 = 0.5 * static_log2
    gaspers_li_static_log2 = n * safe_log2(1.7956)
    gaspers_li_dsatur_log2 = log2_sum([x * safe_log2(1.7956) for x in active_nodes])
    # Conservative first pass: DSATUR+ and Snail enhancements use the same
    # residual vertex counts until stronger learnt-clause restrictions are traced.
    gaspers_li_dsatur_plus_log2 = gaspers_li_dsatur_log2
    avg_delta_credit = sum(
        max(0.0, safe_log2(a) - safe_log2(p)) + safe_log2(1.0 + b) + safe_log2(1.0 + c)
        for a, p, b, c in zip(active_actions, next_actions, back_delta, clause_delta)
    ) / max(len(rows), 1)
    gaspers_li_snail_log2 = max(0.0, gaspers_li_dsatur_log2 - avg_delta_credit)
    dsatur_pure_log2 = log2_sum([0.5 * safe_log2(x) for x in dsatur_actions])
    dsatur_hybrid_log2 = log2_sum([safe_log2(x) for x in dsatur_actions])
    dsatur_plus_hybrid_log2 = log2_sum([safe_log2(x) for x in dsatur_plus_ties])

    snail_domain_log2 = log2_sum([0.5 * safe_log2(x) for x in next_actions])
    # Measured-delta proxy: use post-propagation domains and credit observed
    # backjump / learning events only when they occur at the same decision.
    measured_delta_credit = sum(
        safe_log2(1.0 + b) + safe_log2(1.0 + c)
        for b, c in zip(back_delta, clause_delta)
    ) / max(len(rows), 1)
    snail_hybrid_log2 = max(0.0, min(dsatur_plus_hybrid_log2, snail_domain_log2) - measured_delta_credit)

    return {
        "trace": str(trace),
        "steps": len(rows),
        "n": n,
        "k": k,
        "static_quantum_log2": static_log2,
        "global_grover_log2": global_grover_log2,
        "gaspers_li_static_log2": gaspers_li_static_log2,
        "gaspers_li_dsatur_log2": gaspers_li_dsatur_log2,
        "gaspers_li_dsatur_plus_log2": gaspers_li_dsatur_plus_log2,
        "gaspers_li_snail_log2": gaspers_li_snail_log2,
        "dsatur_pure_q_log2": dsatur_pure_log2,
        "dsatur_hybrid_log2": dsatur_hybrid_log2,
        "dsatur_plus_hybrid_log2": dsatur_plus_hybrid_log2,
        "snail_hybrid_log2": snail_hybrid_log2,
        "static_vs_snail_log2_gap": static_log2 - snail_hybrid_log2,
        "gaspers_li_vs_native_snail_log2_gap": gaspers_li_static_log2 - snail_hybrid_log2,
        "avg_propagation_delta_log2": sum(max(0.0, safe_log2(a) - safe_log2(p)) for a, p in zip(active_actions, next_actions)) / max(len(rows), 1),
        "avg_backjump_delta": sum(back_delta) / max(len(rows), 1),
        "avg_clause_delta": sum(clause_delta) / max(len(rows), 1),
    }


def graph_size(path: Path) -> tuple[int, int]:
    with path.open(encoding="utf-8") as f:
        for line in f:
            if line.startswith("p "):
                parts = line.split()
                return int(parts[2]), int(parts[3])
    raise ValueError(f"no p line in {path}")


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--runs", default="results/snail_trace_runs.csv")
    parser.add_argument("--output", default="results/five_object_proxy.csv")
    args = parser.parse_args()
    root = Path.cwd()
    with (root / args.runs).open(encoding="utf-8") as f:
        runs = list(csv.DictReader(f))

    summaries = []
    for run in runs:
        if run["exit_code"] not in {"0", "1", "2"}:
            continue
        n, _ = graph_size(root / run["instance"])
        summary = summarize_trace(root / run["trace"], n, int(run["colors"]))
        summary["label"] = run["label"]
        summary["instance"] = run["instance"]
        summaries.append(summary)

    out = root / args.output
    with out.open("w", newline="", encoding="utf-8") as f:
        fieldnames = [
            "label",
            "instance",
            "n",
            "k",
            "steps",
            "static_quantum_log2",
            "global_grover_log2",
            "gaspers_li_static_log2",
            "gaspers_li_dsatur_log2",
            "gaspers_li_dsatur_plus_log2",
            "gaspers_li_snail_log2",
            "dsatur_pure_q_log2",
            "dsatur_hybrid_log2",
            "dsatur_plus_hybrid_log2",
            "snail_hybrid_log2",
            "static_vs_snail_log2_gap",
            "gaspers_li_vs_native_snail_log2_gap",
            "avg_propagation_delta_log2",
            "avg_backjump_delta",
            "avg_clause_delta",
            "trace",
        ]
        writer = csv.DictWriter(f, fieldnames=fieldnames)
        writer.writeheader()
        writer.writerows(summaries)
    print(f"wrote {out}")


if __name__ == "__main__":
    main()
