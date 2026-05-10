from __future__ import annotations

import argparse
import csv
from pathlib import Path


def read_csv(path: Path) -> list[dict[str, str]]:
    with path.open(encoding="utf-8") as f:
        return list(csv.DictReader(f))


def median(xs: list[float]) -> float:
    xs = sorted(xs)
    if not xs:
        return 0.0
    mid = len(xs) // 2
    return xs[mid] if len(xs) % 2 else (xs[mid - 1] + xs[mid]) / 2


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--output-dir", default="figures")
    args = parser.parse_args()
    outdir = Path(args.output_dir)
    outdir.mkdir(parents=True, exist_ok=True)

    import matplotlib.pyplot as plt

    files = {
        "planted": Path("results/planted_trace.csv"),
        "geometric": Path("results/geometric_trace.csv"),
        "erdos": Path("results/erdos_trace.csv"),
    }
    summaries = {}
    for name, path in files.items():
        rows = read_csv(path)
        summaries[name] = {
            "trace_log2": [float(r["trace_log2_compression"]) for r in rows],
            "raw_actions": [float(r["raw_actions"]) for r in rows],
            "sat_actions": [float(r["saturation_actions"]) for r in rows],
            "round": [float(r["round_improvement"]) for r in rows],
        }

    labels = list(summaries)
    fig, ax = plt.subplots(figsize=(7, 4.5))
    ax.bar(labels, [median(summaries[x]["trace_log2"]) for x in labels])
    ax.set_ylabel("median trace log2 compression")
    ax.set_title("Saturation-guided residual trace compression")
    fig.tight_layout()
    fig.savefig(outdir / "trace_log2_compression.png", dpi=180)
    plt.close(fig)

    fig, ax = plt.subplots(figsize=(7, 4.5))
    x = range(len(labels))
    ax.bar([i - 0.18 for i in x], [median(summaries[l]["raw_actions"]) for l in labels], width=0.36, label="all legal actions")
    ax.bar([i + 0.18 for i in x], [median(summaries[l]["sat_actions"]) for l in labels], width=0.36, label="saturation-guided")
    ax.set_xticks(list(x), labels)
    ax.set_ylabel("median action count")
    ax.set_yscale("log")
    ax.set_title("Residual action-space sizes")
    ax.legend()
    fig.tight_layout()
    fig.savefig(outdir / "action_count_comparison.png", dpi=180)
    plt.close(fig)

    print(f"wrote figures to {outdir}")


if __name__ == "__main__":
    main()
