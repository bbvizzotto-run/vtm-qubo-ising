#!/usr/bin/env bash
set -euo pipefail
if [ "$#" -lt 6 ]; then
  echo "Usage: $0 INPUT.yuv WIDTH HEIGHT FPS FRAMES QP [VTM_ROOT]" >&2; exit 2
fi
INPUT="$1"; W="$2"; H="$3"; FPS="$4"; FRAMES="$5"; QP="$6"
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
if [ -f "$ROOT/../source/Lib/EncoderLib/IntraSearch.cpp" ]; then
  DEFAULT_VTM="$(cd "$ROOT/.." && pwd)"
else
  DEFAULT_VTM="$ROOT/VTM-24.0-QUBO"
fi
VTM_ROOT="${7:-$DEFAULT_VTM}"
ENC="${VTM_ENCODER:-$VTM_ROOT/bin/EncoderAppStatic}"
[ -x "$ENC" ] || ENC="$VTM_ROOT/build/bin/EncoderAppStatic"
mkdir -p "$ROOT/results"
export VTM_QUBO_ENABLE="${VTM_QUBO_ENABLE:-1}"
export VTM_QUBO_AUDIT_ONLY="${VTM_QUBO_AUDIT_ONLY:-0}"
export VTM_QUBO_SOLVER="${VTM_QUBO_SOLVER:-anneal}"
export VTM_QUBO_K="${VTM_QUBO_K:-8}"
export VTM_QUBO_L="${VTM_QUBO_L:-3}"
export VTM_QUBO_ETA="${VTM_QUBO_ETA:-0.15}"
export VTM_QUBO_SIGMA="${VTM_QUBO_SIGMA:-8}"
export VTM_QUBO_BUDGET_US="${VTM_QUBO_BUDGET_US:-200}"
export VTM_QUBO_SEED="${VTM_QUBO_SEED:-12345}"
export VTM_QUBO_LOG="$ROOT/results/qubo_cu_log.csv"
"$ENC" -c "$VTM_ROOT/cfg/encoder_intra_vtm.cfg" \
  -i "$INPUT" -wdt "$W" -hgt "$H" -fr "$FPS" -f "$FRAMES" -q "$QP" \
  -b "$ROOT/results/example_qp${QP}.bin" -o /dev/null 2>&1 | tee "$ROOT/results/example_qp${QP}.log"
