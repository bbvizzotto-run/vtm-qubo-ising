# VTM-QUBO-Ising: Real-Time Candidate-Subset Selection for VTM-24.0

This repository provides a framework for integrating and evaluating a **QUBO-guided candidate-subset selector** within the **Versatile Video Coding (VVC)** reference software (**VTM-24.0**). The selector optimizes the luma intra-mode decision process by reducing the number of candidates evaluated in the full rate-distortion optimization (RDO) loop based on a fixed-budget combinatorial formulation.

## Overview

The core contribution is a C++ implementation that intercepts VTM's regular candidate list after rough-mode decision (RMD) but before the final RDO stage. It supports multiple selection strategies, including:
- **Top-L**: Deterministic selection of the best candidates by proxy cost.
- **Greedy**: Fast heuristic for relevance and diversity.
- **Exact Enumeration**: Optimal subset selection for small candidate pools.
- **Simulated Annealing**: A real-time oriented Ising solver for fixed-cardinality optimization.

## Repository Structure

- `overlay/`: C++ source code for the `QuboSubsetSelector` and its integration hooks.
- `scripts/`: Tools for bootstrapping VTM, building the project, and running experiments.
- `docs/`: Technical notes on implementation, experiment stages, and validation.
- `tests/`: Standalone unit tests for the selector component.
- `experiments/`: Configuration templates for encoder sweeps.

## Getting Started

### 1. Materialize the Modified VTM Source Tree

This repository contains the modification layer. To create a complete VTM-24.0 source tree with the integrated selector, run the bootstrap script:

#### Linux
```bash
chmod +x scripts/*.sh
./scripts/bootstrap_vtm24.sh
```

#### Windows (PowerShell)
```powershell
Set-ExecutionPolicy -Scope Process Bypass
.\scripts\bootstrap_vtm24.ps1
```

The script will download the official VTM-24.0 tag (`ca331de2`) and apply the `overlay` patches. The resulting tree will be in `VTM-24.0-QUBO/`.

### 2. Build the Encoder

You can build the modified VTM using the provided scripts:

```bash
./scripts/build_release.sh
```

### 3. Usage and Validation

#### Stage 0: Candidate-List Audit
Before enabling pruning, run an audit to characterize the encoder's behavior (list sizes, proxy cost availability, and instrumentation overhead):

```bash
./scripts/run_list_audit.sh INPUT.yuv WIDTH HEIGHT FPS FRAMES QP
python3 scripts/summarize_cu_latency.py results/audit/*.csv -o results/audit/summary.csv
```

#### Running Experiments
Enable the selector via environment variables:

```bash
export VTM_QUBO_ENABLE=1
export VTM_QUBO_SOLVER=anneal
export VTM_QUBO_L=3
export VTM_QUBO_K=8
./scripts/run_ai_example.sh INPUT.yuv WIDTH HEIGHT FPS FRAMES QP
```

## Runtime Configuration

The selector behavior is controlled by environment variables:
- `VTM_QUBO_ENABLE`: Enable/disable the selector (`0` or `1`).
- `VTM_QUBO_AUDIT_ONLY`: Log list statistics without pruning (`0` or `1`).
- `VTM_QUBO_SOLVER`: Selection strategy (`topl`, `greedy`, `exact`, `anneal`).
- `VTM_QUBO_K`: Maximum size of the eligible candidate pool.
- `VTM_QUBO_L`: Target total size for the final RDO list.
- `VTM_QUBO_ETA`: Weight for the redundancy penalty in the QUBO objective.
- `VTM_QUBO_SIGMA`: Scaling factor for angular similarity.
- `VTM_QUBO_BUDGET_US`: Time budget in microseconds for the solver.

## External Validation

To verify the integration independently:
1. Run `tests/build/test_qubo_subset` to validate the C++ selector logic.
2. Compare the bitstream of `VTM_QUBO_ENABLE=0` against the baseline VTM-24.0 to ensure no regression in the default path.
3. Use the audit mode to verify that the instrumentation does not affect the encoding results.

## License

This project is intended for research and evaluation. Please refer to `LICENSE_NOTICE.md` and the original VTM license for terms of use.
