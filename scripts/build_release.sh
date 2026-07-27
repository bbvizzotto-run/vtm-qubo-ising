#!/usr/bin/env bash
set -euo pipefail
KIT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
if [ -f "$KIT_ROOT/../source/Lib/EncoderLib/IntraSearch.cpp" ]; then
  DEFAULT_VTM="$(cd "$KIT_ROOT/.." && pwd)"
else
  DEFAULT_VTM="$KIT_ROOT/VTM-24.0-QUBO"
fi
VTM_ROOT="${1:-$DEFAULT_VTM}"
cmake -S "$VTM_ROOT" -B "$VTM_ROOT/build" -DCMAKE_BUILD_TYPE=Release
cmake --build "$VTM_ROOT/build" --config Release -j "${JOBS:-$(nproc 2>/dev/null || echo 4)}"
