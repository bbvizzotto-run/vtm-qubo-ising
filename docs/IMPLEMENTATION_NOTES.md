# Implementation notes

## VTM insertion point

The patcher inserts the selector after VTM's existing PBINTRA processing and immediately before `numNonISPModes` is captured, ISP placeholders are appended, and the full-RDO loop begins. This preserves candidate generation, ISP reservation, and the standard final RDO decision.

## Mandatory and eligible candidates

VTM can append entries whose `candCostList` value is zero or absent, including forced safety/MPM cases and some unsupported-size MIP paths. Such entries do not carry a proxy cost comparable with the ordinary RMD-ranked candidates. The implementation therefore separates:

- **Mandatory set A:** missing, non-finite, zero, or negative proxy cost; always preserved.
- **Eligible set E:** positive finite proxy cost; sorted, optionally capped by `K_max`, and optimized.

The target `L` counts mandatory plus selected eligible entries. When the requested reduction is not well-defined or safe, the original list is retained.

## Objective and solver behavior

The eligible proxy costs are normalized per call. The subset objective combines normalized cost with a pairwise similarity penalty based on angular proximity and mode family. Top-L, greedy, exact enumeration, and simulated annealing operate on the same objective and retained-list budget.

The annealer uses fixed-cardinality swap moves; every visited state is feasible. The runtime implementation therefore does not need to evaluate a large cardinality penalty, while the manuscript keeps the equivalent QUBO penalty formulation for solver-independent exposition.

Exact enumeration checks the declared deadline and falls back to Top-L when it cannot complete. Annealing consumes its assigned search window by design. The CSV reports both solver incompleteness and the measured end-to-end deadline-violation flag, because operating-system scheduling and instrumentation can cause elapsed time to exceed the declared budget.

## Audit-only mode

Set `VTM_QUBO_ENABLE=1` and `VTM_QUBO_AUDIT_ONLY=1` to log the unmodified regular candidate list. This mode is intended for the first experiment: measure actual list size and mandatory/eligible frequencies by CU size, QP, and sequence before finalizing `K_max` and `L`.

## Environment variables

Environment variables are read once per encoder process:

- `VTM_QUBO_ENABLE`
- `VTM_QUBO_AUDIT_ONLY`
- `VTM_QUBO_SOLVER`
- `VTM_QUBO_K`
- `VTM_QUBO_L`
- `VTM_QUBO_ETA`
- `VTM_QUBO_SIGMA`
- `VTM_QUBO_BUDGET_US`
- `VTM_QUBO_SEED`
- `VTM_QUBO_ANCHOR`
- `VTM_QUBO_LOG`

## Provenance and patch safety

The bootstrap scripts pin official VTM-24.0 and its release commit. The patcher fails loudly if the expected include or RDO-list insertion anchors are absent. `QuboSubsetSelector.cpp` is discovered automatically by EncoderLib's CMake source glob.
