#!/usr/bin/env bash
# Integrate a verified task onto main of the shared bare repository. LOCKED (Leader-owned).
#   ./scripts/submit_task.sh <TASK_ID>
# 1. full gate in your working copy (verify_task.py)       — fix every FAIL before submitting
# 2. under an exclusive lock: clone latest main, copy ONLY your owned files, re-run the fast gate on
#    the integrated tree, commit, push main (+ branch task/<ID>)
# 3. write ./receipt-<TASK_ID>.json (attach it to your completion comment)
set -euo pipefail
if [ $# -lt 1 ]; then echo "usage: $0 <TASK_ID>" >&2; exit 2; fi
TASK_ID="$1"
export PATH="$HOME/.elan/bin:$PATH"
BARE_REPO="${LEAN_C23_BARE_REPO:-$HOME/repos/lean-c23.git}"
LOCK_FILE="${LEAN_C23_LOCK_FILE:-$HOME/repos/lean-c23.lock}"
WORK_ROOT="$(pwd)"

echo "=== [1/4] Full verification gate for ${TASK_ID} in ${WORK_ROOT} ==="
if ! python3 ./scripts/verify_task.py --task "${TASK_ID}" > ".verify-${TASK_ID}.log" 2>&1; then
  tail -n 60 ".verify-${TASK_ID}.log"
  echo "verify_task.py FAILED — fix the failures above, then re-run submit_task.sh" >&2
  exit 1
fi
tail -n 3 ".verify-${TASK_ID}.log"
VERIFY_JSON="$(tail -n 1 ".verify-${TASK_ID}.log")"

echo "=== [2/4] Waiting for the integration lock ${LOCK_FILE} ==="
mkdir -p "$(dirname "${LOCK_FILE}")"
(
  flock -x -w 3600 200 || { echo "could not acquire integration lock within 1h" >&2; exit 1; }
  TMP_INT="$(mktemp -d "${WORK_ROOT}/.integrate-${TASK_ID}-XXXXXX")"
  trap 'rm -rf "${TMP_INT}"' EXIT
  git clone --quiet "${BARE_REPO}" "${TMP_INT}/repo"
  if [ -d "${WORK_ROOT}/.lake" ]; then cp -a "${WORK_ROOT}/.lake" "${TMP_INT}/repo/.lake" 2>/dev/null || true; fi
  python3 - "${TASK_ID}" "${WORK_ROOT}" "${TMP_INT}/repo" <<'PY'
import json, os, shutil, sys
sys.path.insert(0, os.path.join(sys.argv[2], "scripts"))
from pathlib import Path
from c23common import expand_owned
task, src, dst = sys.argv[1], Path(sys.argv[2]), Path(sys.argv[3])
owned = json.load(open(src / "tasks_manifest.json"))[task]["owned_files"]
have = set(expand_owned(owned, src))
old = set(expand_owned(owned, dst))
for f in sorted(old - have):          # owned files deleted in the working copy
    os.remove(dst / f)
    print("removed", f)
for f in sorted(have):
    (dst / f).parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(src / f, dst / f)
print("integrated %d owned files" % len(have))
PY
  cd "${TMP_INT}/repo"
  git config user.name "lean-c23 ${TASK_ID}"
  git config user.email "${TASK_ID}@lean-c23.local"
  echo "=== [3/4] Fast gate on the integrated tree (latest main + your files) ==="
  if ! python3 ./scripts/verify_task.py --task "${TASK_ID}" --base-ref origin/main --fast > "${WORK_ROOT}/.integrate-verify-${TASK_ID}.log" 2>&1; then
    tail -n 60 "${WORK_ROOT}/.integrate-verify-${TASK_ID}.log"
    echo "Integrated tree FAILS the fast gate (conflict with work merged meanwhile). Pull main (git pull), fix, resubmit." >&2
    exit 1
  fi
  git add -A
  if git diff --cached --quiet; then echo "No changes relative to main."; else git commit -q -m "${TASK_ID}: $(python3 -c "import json;print(json.load(open('tasks_manifest.json'))['${TASK_ID}']['title'][:72])")"; fi
  COMMIT_SHA="$(git rev-parse HEAD)"
  git push -q "${BARE_REPO}" "HEAD:refs/heads/task/${TASK_ID}" --force
  git push -q "${BARE_REPO}" "HEAD:refs/heads/main"
  cd "${WORK_ROOT}"
  python3 - "${TASK_ID}" "${COMMIT_SHA}" "${VERIFY_JSON}" <<'PY'
import hashlib, json, os, sys, time
sys.path.insert(0, "scripts")
from c23common import expand_owned
task, sha, vj = sys.argv[1], sys.argv[2], sys.argv[3]
try:
    v = json.loads(vj)
except Exception:
    v = {"raw": vj}
owned = json.load(open("tasks_manifest.json"))[task]["owned_files"]
files = {f: hashlib.sha256(open(f, "rb").read()).hexdigest() for f in expand_owned(owned)}
rec = {"task_id": task, "status": "merged_to_main", "commit_sha": sha,
       "timestamp_utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()), "verification": v, "files": files}
open("receipt-%s.json" % task, "w").write(json.dumps(rec, indent=2) + "\n")
print("wrote receipt-%s.json (commit %s)" % (task, sha[:12]))
PY
) 200>"${LOCK_FILE}"
echo "=== [4/4] DONE. Attach ./receipt-${TASK_ID}.json to your completion comment and set the issue to in_review. ==="
