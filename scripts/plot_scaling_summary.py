from __future__ import annotations

import argparse
import csv
from pathlib import Path


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--input", default="results/empirical_scaling_summary.md")
    parser.add_argument("--output", default="figures/empirical_scaling_summary.png")
    args = parser.parse_args()

    import matplotlib.pyplot as plt

    rows = []
    for line in Path(args.input).read_text(encoding="utf-8").splitlines():
        if not line.startswith("| ") or line.startswith("| family") or line.startswith("|---"):
            continue
        parts = [p.strip() for p in line.strip("|").split("|")]
        rows.append(
            {
                "family": parts[0],
                "metric": parts[1].replace("_", "\n"),
                "model": parts[2],
                "challenge_rmse": float(parts[6]),
            }
        )

    labels = [f"{r['family']}\n{r['metric']}" for r in rows]
    values = [r["challenge_rmse"] for r in rows]
    colors = {"exp": "#1f77b4", "poly": "#2ca02c", "sqrt_exp": "#ff7f0e"}
    bar_colors = [colors.get(r["model"], "#777777") for r in rows]

    fig, ax = plt.subplots(figsize=(11, 4.8))
    ax.bar(range(len(rows)), values, color=bar_colors)
    ax.set_xticks(range(len(rows)), labels, rotation=45, ha="right", fontsize=8)
    ax.set_ylabel("challenge RMSE (log2 units)")
    ax.set_title("Empirical scaling model check")
    handles = [
        plt.Rectangle((0, 0), 1, 1, color=color, label=model)
        for model, color in colors.items()
    ]
    ax.legend(handles=handles, title="best model", fontsize=8)
    fig.tight_layout()
    out = Path(args.output)
    out.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(out, dpi=200)
    print(f"wrote {out}")


if __name__ == "__main__":
    main()
