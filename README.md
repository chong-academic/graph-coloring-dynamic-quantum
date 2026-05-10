# Hybrid Quantum Graph Coloring Experiments

This repository contains companion code and data for experiments on dynamic
classical front-ends for quantum graph coloring.

It includes:

- `legacy_snail/`: a legacy cdclGCP-style graph-coloring solver implementation
  (`Snail35.c/.h`) with minimal trace-output instrumentation.
- `scripts/`: Python scripts for running traces and producing proxy tables.
- `data/`: DIMACS/COLOR graph-coloring benchmark instances used in the experiments.
- `results/`: generated summary CSV/Markdown tables.
- `figures/`: generated figures used for review.

Paper drafts, internal planning notes, and submission checklists are not part of
the public companion repository.

## Reproduce

Install Python dependencies:

```powershell
pip install -r requirements.txt
```

Build the traced solver:

```powershell
gcc .\legacy_snail\Snail35.c -O2 -o .\legacy_snail\snail35_trace.exe
```

Regenerate the main experimental outputs:

```powershell
python .\scripts\run_snail_traces.py --exe legacy_snail/snail35_trace.exe
python .\scripts\summarize_five_object_proxy.py
python .\scripts\summarize_hardware_encoding_proxy.py
python .\scripts\fit_empirical_scaling.py
python .\scripts\make_scaling_summary.py
python .\scripts\plot_scaling_summary.py
python .\scripts\generate_structured_variants.py --samples 20
python .\scripts\run_variant_traces.py --trace-limit 5000
python .\scripts\summarize_variant_scaling.py
python .\scripts\plot_variant_scaling.py
python .\scripts\plot_five_object_proxy.py --exclude-prefix --output figures\static_dynamic_matrix_core.png
```

The main summary files are:

- `results/five_object_proxy.csv`
- `results/five_object_proxy_table.md`
- `results/hardware_encoding_proxy.csv`
- `results/empirical_scaling_fits.csv`
- `results/empirical_scaling_summary.md`

Large per-decision trace CSVs are ignored by git and can be regenerated with
`scripts/run_snail_traces.py`.
