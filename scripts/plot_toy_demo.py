from __future__ import annotations

import argparse
import csv
from pathlib import Path


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--input", default="results/toy_statevector_demo.csv")
    parser.add_argument("--output", default="figures/toy_statevector_demo.png")
    args = parser.parse_args()
    import matplotlib.pyplot as plt

    with Path(args.input).open(encoding="utf-8") as f:
        rows = list(csv.DictReader(f))
    xs = [int(r["round"]) for r in rows]
    ys = [float(r["marked_probability"]) for r in rows]
    fig, ax = plt.subplots(figsize=(6.5, 4))
    ax.plot(xs, ys, marker="o")
    ax.set_xlabel("Grover iteration")
    ax.set_ylabel("marked-action probability")
    ax.set_title("Toy residual-action amplification")
    fig.tight_layout()
    Path(args.output).parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(args.output, dpi=180)


if __name__ == "__main__":
    main()
