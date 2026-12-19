#!/usr/bin/env python3
"""Lint C test files (metadata schema, expected-output files, feature ids, library subset). LOCKED.

Usage: lint_tests.py [--min N] PATH...
Rules:
  * metadata keys ∈ {FEATURES MODE EXIT ARGS STDIN FILES ORACLE TIMEOUT SKIP-HOST CFLAGS DIAG NODIAG};
    MODE ∈ {run compile compile-fail pp}
  * every DIAG / NODIAG value is a valid Python regex; CFLAGS values are shlex-splittable
  * FEATURES non-empty; every id exists in spec/catalog/{lang,pp,libc}.json
  * run mode: `<name>.expected` must exist (may be empty); pp mode: `<name>.i` must exist
  * tests outside tests/c/libc/ may only include the oracle_rt header subset and must not use
    floating printf conversions (see tests/oracle_rt/README.md)
  * at least --min tests under the given paths
"""
from __future__ import annotations

import argparse
import json
import re
import shlex
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from c23common import ROOT  # noqa: E402
from run_tests import META_RE, TESTS, parse_meta  # noqa: E402

KEYS = {"FEATURES", "MODE", "EXIT", "ARGS", "STDIN", "FILES", "ORACLE", "TIMEOUT", "SKIP-HOST", "CFLAGS", "DIAG",
        "NODIAG"}
MODES = {"run", "compile", "compile-fail", "pp"}
ALLOWED_HDRS = {"stddef.h", "stdint.h", "limits.h", "stdbool.h", "stdarg.h", "stdalign.h", "stdnoreturn.h",
                "iso646.h", "float.h", "stdio.h", "stdlib.h", "string.h"}
INCLUDE_RE = re.compile(r'^\s*#\s*include\s*<([^>]+)>', re.M)
STR_RE = re.compile(r'"(?:\\.|[^"\\\n])*"')
FLOAT_CONV_RE = re.compile(r'%[-+ #0]*(?:\d+|\*)?(?:\.(?:\d+|\*))?(?:hh|h|ll|l|L|j|z|t)?[fFeEgGaA]')
ASM_KW_RE = re.compile(r'\b(?:__asm__|__asm|asm)\b(?:\s+(?:volatile|__volatile__|inline|goto))*\s*\(')


def strip_asm(src: str) -> str:
    """Remove asm statements / asm labels (keyword through the matching parenthesis) so register names in
    their strings (%eax, %edi, ...) are not taken for printf conversions (FIX-P2-MAN60)."""
    out, i = [], 0
    for m in ASM_KW_RE.finditer(src):
        if m.start() < i:
            continue
        out.append(src[i:m.start()])
        j, depth = m.end(), 1
        while j < len(src) and depth:
            c = src[j]
            if c == '"':
                j += 1
                while j < len(src) and src[j] != '"':
                    j += 2 if src[j] == "\\" else 1
            elif c == "(":
                depth += 1
            elif c == ")":
                depth -= 1
            j += 1
        i = j
    out.append(src[i:])
    return "".join(out)


def catalog_ids() -> set:
    ids = set()
    for name in ("lang", "pp", "libc"):
        p = ROOT / "spec" / "catalog" / (name + ".json")
        if p.exists():
            data = json.loads(p.read_text())
            for f in data.get("features", []):
                ids.add(f["id"])
    return ids


def lint_file(p: Path, ids: set) -> list:
    errs = []
    rel = str(p.relative_to(TESTS))
    src = p.read_text(errors="replace")
    for line in src.splitlines()[:40]:
        m = META_RE.match(line)
        if m and m.group(1) not in KEYS:
            errs.append("unknown metadata key %s" % m.group(1))
    meta = parse_meta(p)
    if meta["MODE"] not in MODES:
        errs.append("bad MODE %s" % meta["MODE"])
    if not meta["FEATURES"]:
        errs.append("missing // FEATURES:")
    for f in meta["FEATURES"]:
        if ids and f not in ids:
            errs.append("unknown feature id %s" % f)
    if meta["MODE"] == "run" and not p.with_suffix(".expected").exists():
        errs.append("missing %s" % p.with_suffix(".expected").name)
    if meta["MODE"] == "pp" and not p.with_suffix(".i").exists():
        errs.append("missing %s" % p.with_suffix(".i").name)
    for f in meta.get("FILES", "").split():
        if not (p.parent / f).exists():
            errs.append("FILES entry %s does not exist" % f)
    for k in ("DIAG", "NODIAG"):
        for rx in meta.get(k, []):
            try:
                re.compile(rx, re.M)
            except re.error as e:
                errs.append("invalid %s regex /%s/: %s" % (k, rx, e))
    if "CFLAGS" in meta:
        try:
            shlex.split(meta["CFLAGS"])
        except ValueError as e:
            errs.append("bad CFLAGS %r: %s" % (meta["CFLAGS"], e))
    if not rel.startswith("libc/"):
        for h in INCLUDE_RE.findall(src):
            if h not in ALLOWED_HDRS:
                errs.append("header <%s> not allowed outside tests/c/libc (oracle_rt subset)" % h)
        for s in STR_RE.findall(strip_asm(src)):
            if FLOAT_CONV_RE.search(s):
                errs.append("floating printf conversion in %s (not allowed outside tests/c/libc)" % s[:40])
    return errs


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--min", type=int, default=0)
    ap.add_argument("paths", nargs="+")
    a = ap.parse_args()
    ids = catalog_ids()
    files = []
    for x in a.paths:
        q = Path(x)
        q = q if q.is_absolute() else ROOT / q
        if q.is_dir():
            files += [f for f in sorted(q.rglob("*.c")) if "aux" not in f.relative_to(TESTS).parts]
        elif q.is_file():
            files.append(q)
    bad = 0
    for f in files:
        errs = lint_file(f, ids)
        if errs:
            bad += 1
            print("%s:\n  %s" % (f.relative_to(ROOT), "\n  ".join(errs)))
    ok = bad == 0 and len(files) >= a.min
    print(json.dumps({"tests": len(files), "with_errors": bad, "min": a.min, "ok": ok}))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
