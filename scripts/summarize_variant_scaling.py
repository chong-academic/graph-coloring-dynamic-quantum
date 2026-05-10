from __future__ import annotations

import argparse
import csv
import math
import random
from collections import defaultdict
from pathlib import Path


def log2_sum(values: list[float]) -> float:
    if not values:
        return 0.0
    m = max(values)
    return m + math.log2(sum(2 ** (v - m) for v in values))


def safe_log2(x: float) -> float:
    return math.log2(max(x, 1.0))


def read_trace(path: Path) -> list[dict[str, str]]:
    with path.open(encoding="utf-8") as f:
        return list(csv.DictReader(f))


def proxy_from_trace(path: Path, n: int, k: int) -> dict[str, float]:
    rows = read_trace(path)
    if not rows:
        return {}
    active_actions = [float(r["active_actions"]) for r in rows]
    dsatur_actions = [float(r["dsatur_actions"]) for r in rows]
    next_actions = active_actions[1:] + [active_actions[-1]]
    back_delta = []
    clause_delta = []
    for i, r in enumerate(rows):
        if i + 1 < len(rows):
            nxt = rows[i + 1]
            back_delta.append(max(0.0, float(nxt["nb_back_before"]) - float(r["nb_back_before"])))
            clause_delta.append(max(0.0, float(nxt["nb_clauses_before"]) - float(r["nb_clauses_before"])))
        else:
            back_delta.append(0.0)
            clause_delta.append(0.0)
    dsatur_q = log2_sum([0.5 * safe_log2(x) for x in dsatur_actions])
    snail_domain = log2_sum([0.5 * safe_log2(x) for x in next_actions])
    measured_credit = sum(safe_log2(1 + b) + safe_log2(1 + c) for b, c in zip(back_delta, clause_delta)) / len(rows)
    return {
        "gaspers_li_static": n * safe_log2(1.7956),
        "dsatur_q": dsatur_q,
        "snail_hybrid": max(0.0, snail_domain - measured_credit),
    }


def quantile(xs: list[float], q: float) -> float:
    xs = sorted(xs)
    if not xs:
        return float("nan")
    idx = min(len(xs) - 1, max(0, int(math.ceil(q * len(xs))) - 1))
    return xs[idx]


def bootstrap_ci(xs: list[float], rng: random.Random, reps: int = 500) -> tuple[float, float]:
    if len(xs) < 2:
        med = quantile(xs, 0.5)
        return med, med
    vals = []
    for _ in range(reps):
        sample = [rng.choice(xs) for _ in xs]
        vals.append(quantile(sample, 0.5))
    return quantile(vals, 0.025), quantile(vals, 0.975)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--runs", default="results/generated_variant_runs.csv")
    parser.add_argument("--output", default="results/generated_variant_scaling.csv")
    parser.add_argument("--seed", type=int, default=20260510)
    args = parser.parse_args()
    root = Path.cwd()
    rng = random.Random(args.seed)
    with (root / args.runs).open(encoding="utf-8") as f:
        runs = list(csv.DictReader(f))

    grouped: dict[tuple[str, str, str], list[float]] = defaultdict(list)
    for r in runs:
        if r["exit_code"] not in {"0", "1", "2"}:
            continue
        proxies = proxy_from_trace(root / r["trace"], int(r["n"]), int(r["colors"]))
        for metric, value in proxies.items():
            grouped[(r["family"], r["n"], metric)].append(value)

    out_rows = []
    for (family, n, metric), values in sorted(grouped.items(), key=lambda x: (x[0][0], int(x[0][1]), x[0][2])):
        lo, hi = bootstrap_ci(values, rng)
        out_rows.append(
            {
                "family": family,
                "n": n,
                "metric": metric,
                "count": len(values),
                "median": f"{quantile(values, 0.5):.6f}",
                "q90": f"{quantile(values, 0.9):.6f}",
                "ci95_low": f"{lo:.6f}",
                "ci95_high": f"{hi:.6f}",
            }
        )
    out = root / args.output
    with out.open("w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=list(out_rows[0]))
        writer.writeheader()
        writer.writerows(out_rows)
    print(f"wrote {out}")


if __name__ == "__main__":
    main()
