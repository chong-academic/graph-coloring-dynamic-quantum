from __future__ import annotations

import argparse
import csv
import re
import subprocess
from pathlib import Path


METRIC_PATTERNS = {
    "nb_unit": re.compile(r"NB_UNIT=\s*(\d+)"),
    "nb_back": re.compile(r"NB_BACK=\s*(\d+)"),
    "nb_branche": re.compile(r"NB_BRANCHE=\s*(\d+)"),
    "nb_delete_clauses": re.compile(r"NB_DELETE_CLAUSES=(\d+)"),
    "nb_clause_used": re.compile(r"NB_CLAUSE_USED=\s*(\d+)"),
    "nb_clauses": re.compile(r"NB_CLAUSES=\s*(\d+)"),
    "nb_clause_unsatisfied": re.compile(r"NB_CLAUSE_UNSATISFIED=\s*(\d+)"),
    "max_clause_length": re.compile(r"MAX_CLAUSE_LENGTH=\s*(\d+)"),
    "min_clause_length": re.compile(r"MIN_CLAUSE_LENGTH=\s*(\d+)"),
    "avg_clause_length": re.compile(r"AVR_CLAUSE_LENGTH=\s*(\d+)"),
    "seconds": re.compile(r"Program terminated in\s*([0-9.]+)\s*seconds"),
}


DEFAULT_CASES = [
    ("data/toy/triangle.col", 2, "toy_triangle_non"),
    ("data/dimacs/cmu/myciel3.col", 3, "myciel3_non"),
    ("data/dimacs/cmu/myciel3.col", 4, "myciel3_yes"),
    ("data/dimacs/cmu/myciel4.col", 4, "myciel4_non"),
    ("data/dimacs/npbench/mug88_1.col", 3, "mug88_1_non"),
    ("data/dimacs/npbench/mug88_1.col", 4, "mug88_1_yes"),
    ("data/dimacs/npbench/1-FullIns_3.col", 3, "1_fullins_3_non"),
    ("data/dimacs/npbench/1-FullIns_3.col", 4, "1_fullins_3_yes"),
    ("data/dimacs/npbench/3-Insertions_3.col", 3, "3_insertions_3_non"),
    ("data/dimacs/npbench/3-Insertions_3.col", 4, "3_insertions_3_yes"),
]


def parse_output(text: str) -> dict[str, str]:
    row: dict[str, str] = {}
    row["status"] = "unknown"
    if "Not " in text and "colorable" in text:
        row["status"] = "noncolorable"
    elif "Colorable, Solution verified" in text:
        row["status"] = "colorable"
    for key, pattern in METRIC_PATTERNS.items():
        match = pattern.search(text)
        row[key] = match.group(1) if match else ""
    return row


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--exe", default="legacy_snail/snail35.exe")
    parser.add_argument("--output", default="results/snail_baselines.csv")
    parser.add_argument("--log-dir", default="results/snail_logs")
    args = parser.parse_args()

    root = Path.cwd()
    out = root / args.output
    log_dir = root / args.log_dir
    out.parent.mkdir(parents=True, exist_ok=True)
    log_dir.mkdir(parents=True, exist_ok=True)

    rows = []
    for rel_path, colors, label in DEFAULT_CASES:
        cmd = [str(root / args.exe), str(root / rel_path), "-nbColors", str(colors), "-f", "1"]
        proc = subprocess.run(cmd, cwd=root, text=True, capture_output=True, check=False)
        text = proc.stdout + proc.stderr
        (log_dir / f"{label}.txt").write_text(text, encoding="utf-8")
        row = {
            "label": label,
            "instance": rel_path,
            "colors": str(colors),
            "exit_code": str(proc.returncode),
        }
        row.update(parse_output(text))
        rows.append(row)

    fieldnames = [
        "label",
        "instance",
        "colors",
        "status",
        "exit_code",
        "nb_unit",
        "nb_back",
        "nb_branche",
        "nb_delete_clauses",
        "nb_clause_used",
        "nb_clauses",
        "nb_clause_unsatisfied",
        "max_clause_length",
        "min_clause_length",
        "avg_clause_length",
        "seconds",
    ]
    with out.open("w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=fieldnames)
        writer.writeheader()
        writer.writerows(rows)
    print(f"wrote {out}")


if __name__ == "__main__":
    main()
