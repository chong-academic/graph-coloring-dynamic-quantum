from __future__ import annotations

import argparse
import csv
from pathlib import Path


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--input", default="results/five_object_proxy.csv")
    parser.add_argument("--output", default="figures/five_object_proxy.png")
    parser.add_argument("--exclude-prefix", action="store_true")
    args = parser.parse_args()

    import matplotlib.pyplot as plt

    with Path(args.input).open(encoding="utf-8") as f:
        rows = list(csv.DictReader(f))
    if args.exclude_prefix:
        rows = [r for r in rows if "prefix" not in r["label"]]

    labels = [r["label"].replace("_non", "").replace("_", "\n") for r in rows]
    series = [
        ("Grover", "global_grover_log2"),
        ("Gaspers-Li", "gaspers_li_static_log2"),
        ("GL+Snail", "gaspers_li_snail_log2"),
        ("DSATUR-Q", "dsatur_pure_q_log2"),
        ("Snail hybrid", "snail_hybrid_log2"),
    ]
    width = 0.16
    x = list(range(len(rows)))

    fig, ax = plt.subplots(figsize=(12, 5.2))
    for j, (name, key) in enumerate(series):
        xs = [i + (j - 2) * width for i in x]
        ys = [float(r[key]) for r in rows]
        ax.bar(xs, ys, width=width, label=name)
    ax.set_xticks(x, labels, fontsize=8)
    ax.set_ylabel("log2 search proxy")
    ax.set_title("Static quantum baselines and dynamic-front-end enhancements")
    ax.legend(ncols=3, fontsize=8)
    fig.tight_layout()
    out = Path(args.output)
    out.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(out, dpi=200)
    print(f"wrote {out}")


if __name__ == "__main__":
    main()
