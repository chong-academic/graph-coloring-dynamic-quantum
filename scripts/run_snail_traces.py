from __future__ import annotations

import argparse
import csv
import subprocess
from pathlib import Path


CASES = [
    ("data/dimacs/cmu/myciel3.col", 3, "myciel3_k3_non"),
    ("data/dimacs/cmu/myciel4.col", 4, "myciel4_k4_non"),
    ("data/dimacs/cmu/myciel5.col", 5, "myciel5_k5_non"),
    ("data/dimacs/npbench/1-FullIns_3.col", 3, "1_fullins_3_k3_non"),
    ("data/dimacs/npbench/2-FullIns_3.col", 4, "2_fullins_3_k4_non"),
    ("data/dimacs/npbench/3-FullIns_3.col", 5, "3_fullins_3_k5_non"),
    ("data/dimacs/npbench/4-FullIns_3.col", 6, "4_fullins_3_k6_non"),
    ("data/dimacs/npbench/2-Insertions_3.col", 3, "2_insertions_3_k3_non"),
    ("data/dimacs/npbench/3-Insertions_3.col", 3, "3_insertions_3_k3_non"),
    ("data/dimacs/npbench/4-Insertions_3.col", 3, "4_insertions_3_k3_non"),
    ("data/dimacs/npbench/4-FullIns_5.col", 8, "4_fullins_5_k8_prefix2000"),
]


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--exe", default="legacy_snail/snail35.exe")
    parser.add_argument("--trace-dir", default="results/snail_traces")
    parser.add_argument("--output", default="results/snail_trace_runs.csv")
    args = parser.parse_args()

    root = Path.cwd()
    trace_dir = root / args.trace_dir
    trace_dir.mkdir(parents=True, exist_ok=True)
    rows = []
    for rel_path, colors, label in CASES:
        trace_path = trace_dir / f"{label}.csv"
        cmd = [
            str(root / args.exe),
            str(root / rel_path),
            "-nbColors",
            str(colors),
            "-f",
            "1",
            "-trace",
            str(trace_path),
        ]
        if label == "4_fullins_5_k8_prefix2000":
            cmd.extend(["-traceLimit", "2000"])
        elif label in {"4_fullins_3_k6_non"}:
            cmd.extend(["-traceLimit", "10000"])
        proc = subprocess.run(cmd, cwd=root, text=True, capture_output=True, check=False)
        rows.append(
            {
                "label": label,
                "instance": rel_path,
                "colors": colors,
                "exit_code": proc.returncode,
                "trace": str(trace_path.relative_to(root)),
                "stdout_tail": " | ".join((proc.stdout + proc.stderr).splitlines()[-5:]),
            }
        )

    out = root / args.output
    out.parent.mkdir(parents=True, exist_ok=True)
    with out.open("w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)
    print(f"wrote {out}")


if __name__ == "__main__":
    main()
