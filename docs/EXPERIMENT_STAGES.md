# JRTIP-oriented experiment stages

## Stage 0 - Candidate-list audit

Run the encoder with `VTM_QUBO_ENABLE=1` and `VTM_QUBO_AUDIT_ONLY=1`. No candidate is removed. Measure the regular list size, mandatory-entry count, eligible-entry count, CU dimensions, QP, and instrumentation overhead. Use these results to select defensible `K_max` and `L` values.

## Stage 1 - Functional correctness

Compare baseline and modified bitstreams for disabled/audit modes. Verify that OneHot-check agrees with direct minimum-cost selection, mandatory candidates are never removed, list order and `ModeInfo` metadata remain aligned, and fallback restores the original list.

## Stage 2 - Solver quality and latency

For tractable list sizes, compare Top-L, greedy, exact enumeration, and annealing under the same subset objective. Report exact match, optimality gap, mean/P50/P95/P99/max latency, incomplete rate, and measured deadline-violation rate.

## Stage 3 - Reduced-frame encoder smoke tests

Use several CTC sequences, QPs, and CU sizes with short frame counts. Check stability, logs, oracle retention instrumentation, candidate reduction, and end-to-end time before launching the full campaign.

## Stage 4 - Full CTC campaign

Run the declared CTC frame counts and repetitions. Compute BD-Rate/BD-PSNR, complete-encoder time, intra-search time, candidate-evaluation reduction, oracle retention, fallback, tail latency, and optional CPU-package energy.
