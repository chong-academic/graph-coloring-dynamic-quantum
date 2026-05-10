from __future__ import annotations

import argparse
import csv
import subprocess
from pathlib import Path


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--manifest", default="data/generated_variants/manifest.csv")
    parser.add_argument("--exe", default="legacy_snail/snail35_trace.exe")
    parser.add_argument("--trace-dir", default="results/generated_variant_traces")
    parser.add_argument("--output", default="results/generated_variant_runs.csv")
    parser.add_argument("--trace-limit", type=int, default=5000)
    args = parser.parse_args()

    root = Path.cwd()
    trace_dir = root / args.trace_dir
    trace_dir.mkdir(parents=True, exist_ok=True)
    with (root / args.manifest).open(encoding="ascii") as f:
        variants = list(csv.DictReader(f))

    rows = []
    for row in variants:
        label = row["label"]
        trace_path = trace_dir / f"{label}.csv"
        cmd = [
            str(root / args.exe),
            str(root / row["path"]),
            "-nbColors",
            row["colors"],
            "-f",
            "1",
            "-trace",
            str(trace_path),
            "-traceLimit",
            str(args.trace_limit),
        ]
        proc = subprocess.run(cmd, cwd=root, text=True, capture_output=True, check=False)
        rows.append(
            {
                **row,
                "exit_code": proc.returncode,
                "trace": str(trace_path.relative_to(root)),
                "stdout_tail": " | ".join((proc.stdout + proc.stderr).splitlines()[-4:]),
            }
        )

    out = root / args.output
    with out.open("w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)
    print(f"wrote {out}")


if __name__ == "__main__":
    main()
