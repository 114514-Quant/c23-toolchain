#!/usr/bin/env bash
# Wave-0 bootstrap (task W0-BOOT). LOCKED (Leader-owned).
# Installs/checks the Lean toolchain, builds the seed, runs the seed checks, records the machine
# environment, creates the shared bare repository with its pre-receive hook, and pushes main.
set -euo pipefail
export PATH="$HOME/.elan/bin:$PATH"
BARE_REPO="${LEAN_C23_BARE_REPO:-$HOME/repos/lean-c23.git}"

echo "=== [1/6] Lean toolchain ==="
if ! command -v elan >/dev/null 2>&1; then
  curl https://elan.lean-lang.org/elan-init.sh -sSf | sh -s -- -y --default-toolchain none
  export PATH="$HOME/.elan/bin:$PATH"
fi
elan toolchain install "$(tr -d '[:space:]' < lean-toolchain)" || true
lean --version
lake --version

echo "=== [2/6] Build seed ==="
lake build

echo "=== [3/6] Seed checks ==="
./.lake/build/bin/c23-unit | tail -n 1 || true   # some seed vectors fail on purpose (stubs)
python3 scripts/audit_lean.py
python3 scripts/lock_specs.py --check
python3 scripts/run_tests.py --suite smoke -v

echo "=== [4/6] Environment ==="
python3 - <<'PY'
import json, os, platform, shutil, subprocess, time
def ver(cmd):
    try:
        return subprocess.run(cmd, capture_output=True, text=True, timeout=60).stdout.splitlines()[0].strip()
    except Exception as e:
        return "unavailable"
tc = subprocess.run(["lean", "--print-prefix"], capture_output=True, text=True).stdout.strip()
info = {
  "timestamp_utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
  "platform": platform.platform(), "nproc": os.cpu_count(),
  "mem_total_kb": next((l.split()[1] for l in open("/proc/meminfo") if l.startswith("MemTotal")), None),
  "lean": ver(["lean", "--version"]), "lean_prefix": tc, "python": ver(["python3", "--version"]),
  "git": ver(["git", "--version"]),
  "gcc": ver(["gcc", "--version"]) if shutil.which("gcc") else None,
  "gnu_as": ver(["as", "--version"]) if shutil.which("as") else None,
  "objdump": bool(shutil.which("objdump")), "readelf": bool(shutil.which("readelf")),
  "strace": bool(shutil.which("strace")),
  "lean_clang": ver([tc + "/bin/clang", "--version"]),
}
json.dump(info, open("BOOTSTRAP_ENV.json", "w"), indent=2)
print(json.dumps(info, indent=2))
PY

echo "=== [5/6] Bare repository ${BARE_REPO} ==="
mkdir -p "$(dirname "${BARE_REPO}")"
if [ -d "${BARE_REPO}" ]; then echo "bare repo already exists; refusing to overwrite" >&2; exit 1; fi
git init --bare --initial-branch=main "${BARE_REPO}"
cat > "${BARE_REPO}/hooks/pre-receive" <<'HOOK'
#!/usr/bin/env bash
# Anti-cheat: audit Lean sources and spec locks of every new main.
set -euo pipefail
export PATH="$HOME/.elan/bin:$PATH"
while read -r oldrev newrev refname; do
  [ "${refname}" = "refs/heads/main" ] || continue
  TMP="$(mktemp -d /tmp/lean-c23-hook-XXXXXX)"
  git archive "${newrev}" | tar -x -C "${TMP}"
  if ! (cd "${TMP}" && python3 scripts/audit_lean.py --root . >/dev/null); then
    (cd "${TMP}" && python3 scripts/audit_lean.py --root . | tail -n 20) >&2
    echo "pre-receive: Lean audit failed" >&2; rm -rf "${TMP}"; exit 1
  fi
  if ! (cd "${TMP}" && python3 scripts/lock_specs.py --check >/dev/null); then
    (cd "${TMP}" && python3 scripts/lock_specs.py --check | tail -n 20) >&2
    echo "pre-receive: locked spec files were modified" >&2; rm -rf "${TMP}"; exit 1
  fi
  rm -rf "${TMP}"
done
HOOK
chmod +x "${BARE_REPO}/hooks/pre-receive"
rm -rf .git
git init -q --initial-branch=main
git config user.name "lean-c23 W0-BOOT"
git config user.email "W0-BOOT@lean-c23.local"
git add -A
git commit -q -m "W0-BOOT: lean-c23 seed (core contracts, walking skeleton, gates)"
git remote add origin "${BARE_REPO}"
git push -q -u origin main

echo "=== prebuilt tree for fast workspace setup ==="
./scripts/refresh_prebuilt.sh "$PWD/.lake"

echo "=== [6/6] Receipt ==="
python3 - "$(git rev-parse HEAD)" "${BARE_REPO}" <<'PY'
import json, sys
env = json.load(open("BOOTSTRAP_ENV.json"))
rec = {"task_id": "W0-BOOT", "status": "merged_to_main", "commit_sha": sys.argv[1], "bare_repo": sys.argv[2], "environment": env}
open("receipt-W0-BOOT.json", "w").write(json.dumps(rec, indent=2) + "\n")
print(json.dumps(rec, indent=2))
PY
