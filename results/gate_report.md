# Saturation-Guided Coloring Gate Report

## Verdict

Pass.

The one-step amplitude-amplification improvement is modest, but the residual
trace compression is strong and stable across three instance families.

## Runs

### Planted 3-colorable

Command:

```powershell
python .\scripts\simulate_saturation_gate.py --instances 200 --n 24 --colors 3 --edge-prob 0.55 --depth-frac 0.35 --noise-swaps 2 --output results\planted_trace.csv --summary results\planted_trace_summary.md --figure figures\planted_trace.png
```

Result:

- median raw actions: 20;
- median saturation actions: 1;
- median one-step round improvement: 1.118;
- median trace log2 compression: 30.3243;
- median trace steps: 16.

### Geometric 3-colorable

Command:

```powershell
python .\scripts\simulate_saturation_gate.py --family geometric --instances 200 --n 24 --colors 3 --radius 0.42 --depth-frac 0.35 --noise-swaps 2 --output results\geometric_trace.csv --summary results\geometric_trace_summary.md --figure figures\geometric_trace.png
```

Result:

- median raw actions: 35;
- median saturation actions: 1;
- median one-step round improvement: 1.0303;
- median trace log2 compression: 29.9361;
- median trace steps: 16.

### Erdos-Renyi filtered 3-colorable

Command:

```powershell
python .\scripts\simulate_saturation_gate.py --family erdos --instances 60 --n 16 --colors 3 --edge-prob 0.28 --depth-frac 0.35 --noise-swaps 1 --output results\erdos_trace.csv --summary results\erdos_trace_summary.md --figure figures\erdos_trace.png
```

Result:

- median raw actions: 23;
- median saturation actions: 1;
- median one-step round improvement: 1.2111;
- median trace log2 compression: 26.4745;
- median trace steps: 11.

## Interpretation

The signal is not a one-shot marked-density effect.  Most legal actions remain
extendable in many residual states, so one-step round improvement is small.

The signal is a residual-trace effect: saturation-guided action sets are much
smaller at almost every step, and the reduction compounds over the coloring
trace.

## Public Framing

Use:

- saturation-guided residual search;
- residual coloring states;
- DSATUR-style action selection;
- quantum action-selection subroutine.

Do not use:

- dynamic basis;
- basis inheritance;
- CHONG;
- mother theorem;
- framework.

## Next Work

- Add non-planted benchmark graphs if available.
- Add static independent-set enumeration comparison.
- Add score-oracle variant.
- Add small statevector demonstration.
