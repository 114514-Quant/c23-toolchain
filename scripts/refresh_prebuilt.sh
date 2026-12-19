#!/usr/bin/env bash
# Refresh the shared prebuilt tree used by setup_workspace.sh (run by gate tasks). LOCKED.
set -euo pipefail
export PATH="$HOME/.elan/bin:$PATH"
BARE_REPO="${LEAN_C23_BARE_REPO:-$HOME/repos/lean-c23.git}"
PREBUILT="${LEAN_C23_PREBUILT:-$HOME/repos/lean-c23-prebuilt}"
if [ -d "${PREBUILT}/.git" ]; then
  git -C "${PREBUILT}" fetch -q origin && git -C "${PREBUILT}" reset -q --hard origin/main
else
  rm -rf "${PREBUILT}"; git clone -q "${BARE_REPO}" "${PREBUILT}"
fi
if [ $# -ge 1 ] && [ -d "$1" ] && [ ! -d "${PREBUILT}/.lake" ]; then cp -a "$1" "${PREBUILT}/.lake"; fi
(cd "${PREBUILT}" && lake build 2>&1 | tail -n 3)
echo "prebuilt refreshed at $(git -C "${PREBUILT}" rev-parse --short HEAD)"
