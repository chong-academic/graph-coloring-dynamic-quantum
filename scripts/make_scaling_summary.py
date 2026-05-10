from __future__ import annotations

import argparse
import csv
from pathlib import Path


def fmt(x: str) -> str:
    try:
        return f"{float(x):.2f}"
    except ValueError:
        return x


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--input", default="results/empirical_scaling_fits.csv")
    parser.add_argument("--output", default="results/empirical_scaling_summary.md")
    args = parser.parse_args()

    with Path(args.input).open(encoding="utf-8") as f:
        rows = list(csv.DictReader(f))

    selected_metrics = {"dsatur_pure_q_log2", "snail_hybrid_log2", "gaspers_li_static_log2"}
    best = {}
    for r in rows:
        if r["metric"] not in selected_metrics:
            continue
        key = (r["family"], r["metric"])
        current = best.get(key)
        if current is None or float(r["challenge_rmse"]) < float(current["challenge_rmse"]):
            best[key] = r

    lines = [
        "| family | metric | best model | support n | challenge n | support RMSE | challenge RMSE |",
        "|---|---|---|---|---|---:|---:|",
    ]
    for key in sorted(best):
        r = best[key]
        lines.append(
            "| {family} | {metric} | {model} | {support} | {challenge} | {srmse} | {crmse} |".format(
                family=r["family"],
                metric=r["metric"].replace("_log2", ""),
                model=r["model"],
                support=r["support_n"],
                challenge=r["challenge_n"],
                srmse=fmt(r["support_rmse"]),
                crmse=fmt(r["challenge_rmse"]),
            )
        )

    out = Path(args.output)
    out.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"wrote {out}")


if __name__ == "__main__":
    main()
