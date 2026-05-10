from __future__ import annotations

import argparse
import csv
from collections import defaultdict
from pathlib import Path


LABELS = {
    "gaspers_li_static": "Gaspers-Li",
    "dsatur_q": "DSATUR-Q",
    "snail_hybrid": "cdclGCP/Snail35",
}


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--input", default="results/generated_variant_scaling.csv")
    parser.add_argument("--output", default="figures/generated_variant_scaling.png")
    args = parser.parse_args()
    import matplotlib.pyplot as plt

    with Path(args.input).open(encoding="utf-8") as f:
        rows = list(csv.DictReader(f))
    by_family: dict[str, list[dict[str, str]]] = defaultdict(list)
    for r in rows:
        by_family[r["family"]].append(r)

    fig, axes = plt.subplots(1, len(by_family), figsize=(11, 4.2), sharey=True)
    if len(by_family) == 1:
        axes = [axes]
    for ax, (family, fam_rows) in zip(axes, sorted(by_family.items())):
        for metric, label in LABELS.items():
            mr = sorted([r for r in fam_rows if r["metric"] == metric], key=lambda x: int(x["n"]))
            xs = [int(r["n"]) for r in mr]
            ys = [float(r["median"]) for r in mr]
            lows = [float(r["median"]) - float(r["ci95_low"]) for r in mr]
            highs = [float(r["ci95_high"]) - float(r["median"]) for r in mr]
            ax.errorbar(xs, ys, yerr=[lows, highs], marker="o", capsize=3, label=label)
        ax.set_title(family)
        ax.set_xlabel("n")
        ax.grid(alpha=0.25)
    axes[0].set_ylabel("median log2 proxy with 95% bootstrap CI")
    axes[-1].legend(fontsize=8)
    fig.tight_layout()
    out = Path(args.output)
    out.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(out, dpi=200)
    print(f"wrote {out}")


if __name__ == "__main__":
    main()
