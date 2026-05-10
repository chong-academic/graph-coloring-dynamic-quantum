from __future__ import annotations

import argparse
import csv
import math
from pathlib import Path


def grover_prob(n: int, marked: set[int], rounds: int) -> list[dict[str, float | int]]:
    amp = [1 / math.sqrt(n)] * n
    rows = []
    for r in range(rounds + 1):
        prob = sum(amp[i] ** 2 for i in marked)
        rows.append({"round": r, "marked_probability": prob})
        for i in marked:
            amp[i] *= -1
        mean = sum(amp) / n
        amp = [2 * mean - a for a in amp]
    return rows


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--actions", type=int, default=8)
    parser.add_argument("--marked", default="0")
    parser.add_argument("--rounds", type=int, default=6)
    parser.add_argument("--output", default="results/toy_statevector_demo.csv")
    args = parser.parse_args()
    marked = {int(x) for x in args.marked.split(",") if x.strip()}
    rows = grover_prob(args.actions, marked, args.rounds)
    out = Path(args.output)
    out.parent.mkdir(parents=True, exist_ok=True)
    with out.open("w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=["round", "marked_probability"])
        writer.writeheader()
        writer.writerows(rows)
    print(f"wrote {out}")


if __name__ == "__main__":
    main()
