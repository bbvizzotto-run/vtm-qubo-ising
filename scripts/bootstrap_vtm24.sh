#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DEST="${1:-$ROOT/VTM-24.0-QUBO}"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
URL="https://vcgit.hhi.fraunhofer.de/jvet/VVCSoftware_VTM/-/archive/VTM-24.0/VVCSoftware_VTM-VTM-24.0.zip"
MIRROR_URL="https://github.com/ruslahnq/vtm-vvc-clone/archive/ca331de230f27e0489df9d2fa6c006e2dcd2ed89.zip"
command -v curl >/dev/null || { echo "curl is required" >&2; exit 1; }
command -v unzip >/dev/null || { echo "unzip is required" >&2; exit 1; }
[ ! -e "$DEST" ] || { echo "Destination already exists: $DEST" >&2; exit 1; }
echo "Downloading pinned VTM-24.0 (official JVET archive)..."
if ! curl -fL --retry 3 "$URL" -o "$TMP/vtm.zip"; then
  echo "Official host unavailable; using an exact GitHub mirror of commit ca331de230f27e0489df9d2fa6c006e2dcd2ed89." >&2
  curl -fL --retry 3 "$MIRROR_URL" -o "$TMP/vtm.zip"
fi
unzip -q "$TMP/vtm.zip" -d "$TMP/unpacked"
SRC="$(find "$TMP/unpacked" -mindepth 1 -maxdepth 1 -type d | head -n1)"
cp -a "$SRC" "$DEST"
python3 "$ROOT/scripts/apply_overlay.py" "$DEST"
mkdir -p "$DEST/qubo-repro" "$DEST/.github/workflows"
cp -a "$ROOT/scripts" "$ROOT/experiments" "$ROOT/docs" "$ROOT/tests" "$ROOT/patches" "$DEST/qubo-repro/"
cp "$ROOT/README.md" "$DEST/README_QUBO.md"
cp "$ROOT/CITATION.cff" "$ROOT/LICENSE_NOTICE.md" "$ROOT/UPSTREAM_VTM.txt" "$DEST/qubo-repro/"
cp "$ROOT/templates/full-tree-build.yml" "$DEST/.github/workflows/qubo-build.yml"
rm -rf "$DEST/qubo-repro/tests/build"
echo "Complete GitHub-ready tree created at: $DEST"
