# Real-Time QUBO-Guided Candidate-Subset Selection for VTM-24.0

GitHub-ready reproducibility package for a JRTIP-oriented study of fixed-budget luma intra-mode candidate selection before full rate-distortion optimization (RDO).

## What this ZIP contains

The archive contains the complete modification layer, source patcher, component tests, experiment scripts, documentation, CI workflows, and a pinned bootstrapper for the official JVET VTM-24.0 tag (`ca331de2`). The upstream VTM source is materialized locally by the bootstrapper so that provenance is explicit and future upstream changes cannot silently enter the experiment.

After bootstrap, the generated `VTM-24.0-QUBO/` directory is a complete modified VTM source tree. It also contains `qubo-repro/` with the scripts and documentation, plus a root GitHub Actions workflow. That generated directory can be initialized and pushed as its own GitHub repository.

## 1. Materialize the complete modified VTM tree

### Windows PowerShell

```powershell
Set-ExecutionPolicy -Scope Process Bypass
.\scripts\bootstrap_vtm24.ps1
```

### Linux

```bash
./scripts/bootstrap_vtm24.sh
```

The resulting full source tree is `VTM-24.0-QUBO/`.

To materialize and immediately package the complete modified source tree, run:

```bash
./scripts/materialize_and_zip.sh
```

or on Windows:

```powershell
.\scripts\materialize_and_zip.ps1
```

This creates `VTM-24.0-QUBO-full-source.zip`. A Portuguese quick-start guide is available in `README_PTBR.md`.

To publish the materialized tree:

```bash
cd VTM-24.0-QUBO
git init
git add .
git commit -m "Add real-time QUBO candidate-subset selector to VTM-24.0"
```

Then create an empty GitHub repository and add its remote normally.

## 2. Build

From the kit directory:

```bash
./scripts/build_release.sh
```

or on Windows:

```powershell
.\scripts\build_release.ps1
```

The same scripts also work from `VTM-24.0-QUBO/qubo-repro/`, where they automatically detect the parent VTM tree.

## 3. Stage 0: audit the real candidate lists

Run this before choosing final `K_max` and `L` values. Audit mode logs the list but does not prune it.

```bash
./scripts/run_list_audit.sh INPUT.yuv 1920 1080 50 32 32
python3 scripts/summarize_cu_latency.py results/audit/*.csv -o results/audit/summary.csv
```

PowerShell:

```powershell
.\scripts\run_list_audit.ps1 -InputYuv INPUT.yuv -Width 1920 -Height 1080 -Fps 50 -Frames 32 -QP 32
python scripts\summarize_cu_latency.py results\audit\*.csv -o results\audit\summary.csv
```

## 4. Model encoding run

```bash
./scripts/run_ai_example.sh INPUT.yuv 1920 1080 50 32 32
```

Default experimental values are `K_max=8`, `L=3`, `eta=0.15`, `sigma=8`, and a 200-us declared selector budget. Override them through the environment variables listed below.

## 5. CTC sweep

Edit `experiments/example_sequences.json`, then run:

```bash
python3 scripts/run_ctc_sweep.py experiments/example_sequences.json --vtm-root VTM-24.0-QUBO
python3 scripts/summarize_cu_latency.py results/ctc/*_cu.csv -o results/ctc/cu_latency_summary.csv
```

## Solver configurations

- `baseline`: selector disabled.
- `topl`: lowest-cost eligible candidates under the same retained-list budget.
- `greedy`: greedy minimization of relevance plus redundancy.
- `exact`: anchored exhaustive subset search for tractable instances.
- `anneal`: deterministic fixed-cardinality simulated annealing.
- `audit-only`: logging without list modification.

## Runtime configuration

- `VTM_QUBO_ENABLE` (`0` or `1`)
- `VTM_QUBO_AUDIT_ONLY` (`0` or `1`)
- `VTM_QUBO_SOLVER` (`topl`, `greedy`, `exact`, `anneal`)
- `VTM_QUBO_K`: maximum optimized eligible-list size
- `VTM_QUBO_L`: target total regular-list size, including mandatory entries
- `VTM_QUBO_ETA`: redundancy weight
- `VTM_QUBO_SIGMA`: angular-similarity scale
- `VTM_QUBO_BUDGET_US`: declared per-call selector budget in microseconds
- `VTM_QUBO_SEED`: deterministic seed
- `VTM_QUBO_ANCHOR` (`0` or `1`)
- `VTM_QUBO_LOG`: optional per-call CSV path

## Standalone component test

```bash
cmake -S tests -B tests/build
cmake --build tests/build
./tests/build/test_qubo_subset
```

## Publication measurements

For JRTIP, report complete-encoder time and intra-search time together with selector mean/P50/P95/P99/max latency, measured deadline violations, fallback and incomplete rates, candidate-evaluation reduction, oracle-mode retention, BD-Rate/BD-PSNR, and optional RAPL energy. Energy is a secondary measured outcome in this cycle, not a QUBO coefficient.

See `docs/EXPERIMENT_STAGES.md`, `docs/IMPLEMENTATION_NOTES.md`, and `docs/VALIDATION_STATUS.md` before running the full campaign.
