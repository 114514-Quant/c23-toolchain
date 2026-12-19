#!/usr/bin/env bash
# Prepare a fresh clone: reuse the prebuilt build directory (if any) to avoid a cold build, then build.
# LOCKED (Leader-owned).
set -euo pipefail
export PATH="$HOME/.elan/bin:$PATH"
PREBUILT="${LEAN_C23_PREBUILT:-$HOME/repos/lean-c23-prebuilt}"
if [ ! -d .lake ] && [ -d "${PREBUILT}/.lake" ]; then
  cp -a "${PREBUILT}/.lake" ./.lake 2>/dev/null || true
  echo "copied prebuilt .lake from ${PREBUILT}"
fi
lake build 2>&1 | tail -n 5
echo "workspace ready: $(git rev-parse --short HEAD)"
