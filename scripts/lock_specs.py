#!/usr/bin/env python3
"""Compute/refresh specs.lock.json (SHA-256 of every locked file). LOCKED (Leader-owned).
Locked globs come from tasks_manifest.json["_locked_globs"].
  lock_specs.py            write specs.lock.json
  lock_specs.py --check    verify the working tree against specs.lock.json (exit 1 on mismatch)
"""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from c23common import LOCKFILE, ROOT, expand_owned, load_manifest, sha256_file  # noqa: E402


def compute() -> dict:
    globs = load_manifest().get("_locked_globs", [])
    files = [f for f in expand_owned(globs) if f != "specs.lock.json"]
    return {f: sha256_file(ROOT / f) for f in files}


def check() -> list:
    if not LOCKFILE.exists():
        return []
    want = json.loads(LOCKFILE.read_text())["files"]
    bad = []
    for f, h in want.items():
        p = ROOT / f
        if not p.exists():
            bad.append((f, "deleted"))
        elif sha256_file(p) != h:
            bad.append((f, "modified"))
    return bad


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--check", action="store_true")
    a = ap.parse_args()
    if a.check:
        bad = check()
        for f, why in bad:
            print("LOCK VIOLATION: %s %s" % (f, why))
        print(json.dumps({"locked_ok": not bad, "violations": len(bad)}))
        return 1 if bad else 0
    files = compute()
    LOCKFILE.write_text(json.dumps({"files": files}, indent=1, sort_keys=True) + "\n")
    print("locked %d files" % len(files))
    return 0


if __name__ == "__main__":
    sys.exit(main())
