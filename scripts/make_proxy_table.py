from __future__ import annotations

import argparse
import csv
from pathlib import Path


def fmt(x: str) -> str:
    return f"{float(x):.1f}"


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--input", default="results/five_object_proxy.csv")
    parser.add_argument("--output", default="results/five_object_proxy_table.md")
    args = parser.parse_args()

    with Path(args.input).open(encoding="utf-8") as f:
        rows = list(csv.DictReader(f))

    lines = [
        "| instance | Grover | Gaspers-Li | GL+Snail | DSATUR-Q | Snail hybrid | GL-Snail gap |",
        "|---|---:|---:|---:|---:|---:|---:|",
    ]
    for r in rows:
        lines.append(
            "| {label} | {grover} | {gl} | {gls} | {dq} | {snail} | {gap} |".format(
                label=r["label"],
                grover=fmt(r["global_grover_log2"]),
                gl=fmt(r["gaspers_li_static_log2"]),
                gls=fmt(r["gaspers_li_snail_log2"]),
                dq=fmt(r["dsatur_pure_q_log2"]),
                snail=fmt(r["snail_hybrid_log2"]),
                gap=fmt(r["gaspers_li_vs_native_snail_log2_gap"]),
            )
        )

    out = Path(args.output)
    out.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"wrote {out}")


if __name__ == "__main__":
    main()
