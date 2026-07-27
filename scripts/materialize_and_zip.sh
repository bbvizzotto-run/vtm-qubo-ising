#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
KIT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"

"$SCRIPT_DIR/bootstrap_vtm24.sh"

FULL_ROOT="$KIT_ROOT/VTM-24.0-QUBO"
OUT_ZIP="$KIT_ROOT/VTM-24.0-QUBO-full-source.zip"

if [[ ! -d "$FULL_ROOT" ]]; then
  echo "Erro: a árvore completa não foi criada em $FULL_ROOT" >&2
  exit 1
fi

rm -f "$OUT_ZIP"
python3 - "$FULL_ROOT" "$OUT_ZIP" <<'PY'
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import sys

root = Path(sys.argv[1]).resolve()
out = Path(sys.argv[2]).resolve()
exclude_parts = {'build', 'results', '__pycache__', '.git'}
with ZipFile(out, 'w', ZIP_DEFLATED, allowZip64=True) as z:
    for path in sorted(root.rglob('*')):
        rel = path.relative_to(root.parent)
        if any(part in exclude_parts for part in rel.parts):
            continue
        if path.is_file():
            z.write(path, rel.as_posix())
print(out)
PY

echo "Árvore completa compactada em: $OUT_ZIP"
