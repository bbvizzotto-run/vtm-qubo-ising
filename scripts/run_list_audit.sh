#!/usr/bin/env bash
set -euo pipefail
if [ "$#" -lt 6 ]; then
  echo "Usage: $0 INPUT.yuv WIDTH HEIGHT FPS FRAMES QP [VTM_ROOT]" >&2
  exit 2
fi
INPUT="$1"; W="$2"; H="$3"; FPS="$4"; FRAMES="$5"; QP="$6"
KIT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
if [ -f "$KIT_ROOT/../source/Lib/EncoderLib/IntraSearch.cpp" ]; then
  DEFAULT_VTM="$(cd "$KIT_ROOT/.." && pwd)"
else
  DEFAULT_VTM="$KIT_ROOT/VTM-24.0-QUBO"
fi
VTM_ROOT="${7:-$DEFAULT_VTM}"
ENC="${VTM_ENCODER:-$VTM_ROOT/bin/EncoderAppStatic}"
[ -x "$ENC" ] || ENC="$VTM_ROOT/build/bin/EncoderAppStatic"
RESULTS="$KIT_ROOT/results/audit"; mkdir -p "$RESULTS"
export VTM_QUBO_ENABLE=1
export VTM_QUBO_AUDIT_ONLY=1
export VTM_QUBO_SOLVER=topl
export VTM_QUBO_K="${VTM_QUBO_K:-8}"
export VTM_QUBO_L="${VTM_QUBO_L:-3}"
export VTM_QUBO_BUDGET_US="${VTM_QUBO_BUDGET_US:-200}"
export VTM_QUBO_LOG="$RESULTS/list_audit_qp${QP}.csv"
"$ENC" -c "$VTM_ROOT/cfg/encoder_intra_vtm.cfg" \
  -i "$INPUT" -wdt "$W" -hgt "$H" -fr "$FPS" -f "$FRAMES" -q "$QP" \
  -b "$RESULTS/list_audit_qp${QP}.bin" -o /dev/null 2>&1 | tee "$RESULTS/list_audit_qp${QP}.log"
