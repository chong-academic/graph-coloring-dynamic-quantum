from __future__ import annotations

import argparse
import random
from pathlib import Path


SOURCES = [
    ("fullins", "data/dimacs/npbench/1-FullIns_3.col", 24, 3),
    ("fullins", "data/dimacs/npbench/2-FullIns_3.col", 40, 4),
    ("fullins", "data/dimacs/npbench/3-FullIns_3.col", 64, 5),
    ("fullins", "data/dimacs/npbench/4-FullIns_3.col", 96, 6),
    ("insertions", "data/dimacs/npbench/2-Insertions_3.col", 30, 3),
    ("insertions", "data/dimacs/npbench/3-Insertions_3.col", 45, 3),
    ("insertions", "data/dimacs/npbench/4-Insertions_3.col", 65, 3),
]


def read_dimacs(path: Path) -> tuple[int, list[tuple[int, int]], list[str]]:
    comments: list[str] = []
    n = 0
    edges: list[tuple[int, int]] = []
    with path.open(encoding="utf-8") as f:
        for line in f:
            line = line.strip()
            if not line:
                continue
            if line.startswith("c"):
                comments.append(line)
            elif line.startswith("p "):
                parts = line.split()
                n = int(parts[2])
            elif line.startswith("e "):
                _, a, b = line.split()
                edges.append((int(a), int(b)))
    return n, edges, comments


def induced_variant(n: int, edges: list[tuple[int, int]], target_n: int, rng: random.Random) -> tuple[int, list[tuple[int, int]]]:
    keep = sorted(rng.sample(range(1, n + 1), target_n))
    keep_set = set(keep)
    remap = {old: i + 1 for i, old in enumerate(keep)}
    new_edges = [(remap[a], remap[b]) for a, b in edges if a in keep_set and b in keep_set]
    return target_n, new_edges


def write_dimacs(path: Path, n: int, edges: list[tuple[int, int]], comments: list[str]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", encoding="ascii", newline="\n") as f:
        for c in comments[:3]:
            f.write(f"{c}\n")
        f.write(f"c generated induced-subgraph variant\n")
        f.write(f"p edge {n} {len(edges)}\n")
        for a, b in edges:
            f.write(f"e {a} {b}\n")


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--out-dir", default="data/generated_variants")
    parser.add_argument("--samples", type=int, default=20)
    parser.add_argument("--seed", type=int, default=20260510)
    args = parser.parse_args()
    root = Path.cwd()
    rng = random.Random(args.seed)
    manifest = []
    for family, rel_source, target_n, colors in SOURCES:
        n, edges, comments = read_dimacs(root / rel_source)
        if target_n > n:
            continue
        for sample in range(args.samples):
            vn, vedges = induced_variant(n, edges, target_n, rng)
            label = f"{family}_n{target_n}_k{colors}_s{sample:02d}"
            rel_out = Path(args.out_dir) / family / f"{label}.col"
            write_dimacs(root / rel_out, vn, vedges, comments)
            manifest.append((label, str(rel_out).replace("\\", "/"), colors, family, target_n, len(vedges), rel_source))
    manifest_path = root / args.out_dir / "manifest.csv"
    manifest_path.parent.mkdir(parents=True, exist_ok=True)
    with manifest_path.open("w", encoding="ascii", newline="\n") as f:
        f.write("label,path,colors,family,n,m,source\n")
        for row in manifest:
            f.write(",".join(map(str, row)) + "\n")
    print(f"wrote {manifest_path} with {len(manifest)} variants")


if __name__ == "__main__":
    main()
