from __future__ import annotations

import argparse
import csv
import math
from dataclasses import dataclass
from pathlib import Path


@dataclass
class FitResult:
    family: str
    metric: str
    model: str
    support_n: str
    challenge_n: str
    alpha: float
    beta: float
    support_rmse: float
    challenge_rmse: float


def family_of(label: str) -> str:
    if label.startswith("myciel"):
        return "myciel"
    if "insertions" in label:
        return "insertions"
    if "fullins" in label:
        return "fullins"
    return "other"


def x_value(model: str, n: float) -> float:
    if model == "poly":
        return math.log2(n)
    if model == "exp":
        return n
    if model == "sqrt_exp":
        return math.sqrt(n)
    raise ValueError(model)


def fit_line(xs: list[float], ys: list[float]) -> tuple[float, float]:
    mx = sum(xs) / len(xs)
    my = sum(ys) / len(ys)
    denom = sum((x - mx) ** 2 for x in xs)
    if denom == 0:
        return my, 0.0
    beta = sum((x - mx) * (y - my) for x, y in zip(xs, ys)) / denom
    alpha = my - beta * mx
    return alpha, beta


def rmse(alpha: float, beta: float, xs: list[float], ys: list[float]) -> float:
    if not xs:
        return float("nan")
    return math.sqrt(sum((alpha + beta * x - y) ** 2 for x, y in zip(xs, ys)) / len(xs))


def fit_family(rows: list[dict[str, str]], family: str, metric: str) -> list[FitResult]:
    fam_rows = [r for r in rows if family_of(r["label"]) == family and "prefix" not in r["label"]]
    fam_rows.sort(key=lambda r: float(r["n"]))
    if len(fam_rows) < 3:
        return []
    split = max(2, len(fam_rows) - 1)
    support = fam_rows[:split]
    challenge = fam_rows[split:]
    results = []
    for model in ["poly", "exp", "sqrt_exp"]:
        sx = [x_value(model, float(r["n"])) for r in support]
        sy = [float(r[metric]) for r in support]
        cx = [x_value(model, float(r["n"])) for r in challenge]
        cy = [float(r[metric]) for r in challenge]
        alpha, beta = fit_line(sx, sy)
        results.append(
            FitResult(
                family=family,
                metric=metric,
                model=model,
                support_n=",".join(r["n"] for r in support),
                challenge_n=",".join(r["n"] for r in challenge),
                alpha=alpha,
                beta=beta,
                support_rmse=rmse(alpha, beta, sx, sy),
                challenge_rmse=rmse(alpha, beta, cx, cy),
            )
        )
    return results


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--input", default="results/five_object_proxy.csv")
    parser.add_argument("--output", default="results/empirical_scaling_fits.csv")
    args = parser.parse_args()
    with Path(args.input).open(encoding="utf-8") as f:
        rows = list(csv.DictReader(f))

    metrics = [
        "static_quantum_log2",
        "gaspers_li_static_log2",
        "dsatur_pure_q_log2",
        "dsatur_hybrid_log2",
        "dsatur_plus_hybrid_log2",
        "snail_hybrid_log2",
    ]
    results: list[FitResult] = []
    for family in ["myciel", "insertions", "fullins"]:
        for metric in metrics:
            results.extend(fit_family(rows, family, metric))

    out = Path(args.output)
    with out.open("w", newline="", encoding="utf-8") as f:
        fieldnames = [
            "family",
            "metric",
            "model",
            "support_n",
            "challenge_n",
            "alpha",
            "beta",
            "support_rmse",
            "challenge_rmse",
        ]
        writer = csv.DictWriter(f, fieldnames=fieldnames)
        writer.writeheader()
        for r in results:
            writer.writerow(r.__dict__)
    print(f"wrote {out}")


if __name__ == "__main__":
    main()
