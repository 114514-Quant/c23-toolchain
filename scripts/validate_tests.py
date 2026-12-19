#!/usr/bin/env python3
"""Validate the EXPECTED OUTPUTS of C tests against an oracle compiler. LOCKED (Leader-owned).

Oracles:
  gcc    system gcc + glibc (`-std=c2x -pedantic-errors` for compile-fail tests)
  clang  Lean's bundled clang 15 + tests/oracle_rt (only for tests outside tests/c/libc/)
  auto   gcc if installed, else clang
Tests with `// ORACLE: none` are skipped; `// ORACLE: gcc` / `clang` force that oracle.
A test's `// CFLAGS:` are applied to the oracle command too: a `-std=...` flag replaces the default
-std=c2x and the other flags are appended, except flags starting with `--` (driver-specific, dropped).
compile-fail tests keep `-pedantic-errors`, so `CFLAGS: -std=c11` + `MODE: compile-fail` checks that
`gcc -std=c11 -pedantic-errors` rejects the file. `// DIAG:` / `// NODIAG:` are not checked by the oracle.
A test the oracle cannot compile (e.g. clang 15 lacks a C23 feature) is reported as `unsupported`
(not an error). Exit 1 iff some test is `mismatch` (wrong expected output / exit status) or a
compile-fail test is accepted by the oracle in strict mode.

Usage: validate_tests.py [--oracle auto|gcc|clang] PATH...   (directories or .c files under tests/c)
"""
from __future__ import annotations

import argparse
import json
import os
import shlex
import shutil
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from c23common import ROOT, lean_toolchain_dir, run  # noqa: E402
from run_tests import TESTS, parse_meta, split_flags, tokens_of  # noqa: E402

ORT = ROOT / "tests" / "oracle_rt"


def oracle_cmd(kind: str, srcs: list, out: str, mode: str, strict: bool, cflags: list = None) -> list:
    # test CFLAGS: the last -std= replaces -std=c2x; the rest is appended, minus `--...` driver flags
    cflags = [f for f in (cflags or []) if not f.startswith("--")]
    std = [f for f in cflags if f.startswith("-std=")]
    rest = [f for f in cflags if not f.startswith("-std=")]
    std_flag = std[-1] if std else "-std=c2x"
    if kind == "gcc":
        base = ["gcc", std_flag, "-fno-builtin", "-no-pie"] + (["-pedantic-errors"] if strict else ["-w"])
        if mode == "pp":
            return base + ["-E", "-P"] + srcs + ["-o", out] + rest
        if mode in ("compile", "compile-fail"):
            return base + ["-fsyntax-only"] + srcs + rest
        return base + srcs + ["-o", out, "-lm"] + rest
    tc = lean_toolchain_dir()
    clang = str(tc / "bin" / "clang")
    base = [clang, std_flag, "-nostdinc", "-isystem", str(ORT / "include"), "-ffreestanding", "-fno-builtin",
            "-fno-stack-protector", "-fno-pic"] + (["-pedantic-errors"] if strict else ["-w"])
    if mode == "pp":
        return base + ["-E", "-P"] + srcs + ["-o", out] + rest
    if mode in ("compile", "compile-fail"):
        return base + ["-fsyntax-only"] + srcs + rest
    return base + ["-static", "-nostdlib", "-fuse-ld=lld", "--ld-path=" + str(tc / "bin" / "ld.lld")] + srcs + \
        [str(ORT / "rt.c"), "-o", out] + rest


def validate_one(path: Path, oracle: str) -> dict:
    meta = parse_meta(path)
    tid = str(path.relative_to(TESTS).with_suffix(""))
    res = {"id": tid}
    want = meta.get("ORACLE", "any")
    if want == "none":
        res["status"] = "skipped"
        return res
    is_libc = tid.startswith("libc/")
    have_gcc = shutil.which("gcc") is not None
    have_clang = lean_toolchain_dir() is not None
    if want == "gcc" or (oracle == "gcc"):
        kind = "gcc" if have_gcc else None
    elif want == "clang" or oracle == "clang":
        kind = "clang" if have_clang and not is_libc else None
    else:
        kind = "gcc" if have_gcc else ("clang" if have_clang and not is_libc else None)
    if kind is None:
        res["status"] = "unvalidated"
        res["detail"] = "no suitable oracle on this machine"
        return res
    res["oracle"] = kind
    mode = meta["MODE"]
    srcs = [str(path)] + [str(path.parent / f) for f in meta.get("FILES", "").split()]
    with tempfile.TemporaryDirectory() as tmp:
        out = str(Path(tmp) / ("o.i" if mode == "pp" else "a.out"))
        rc, so, se = run(oracle_cmd(kind, srcs, out, mode, strict=(mode == "compile-fail"),
                                    cflags=split_flags(meta.get("CFLAGS", ""))), cwd=str(path.parent), timeout=120)
        if mode == "compile-fail":
            res["status"] = "ok" if rc != 0 else "oracle_accepts"
            return res
        if rc != 0:
            res["status"] = "unsupported"
            res["detail"] = (se or so)[-800:]
            return res
        if mode == "compile":
            res["status"] = "ok"
            return res
        if mode == "pp":
            exp = path.with_suffix(".i")
            ok = exp.exists() and tokens_of(Path(out).read_text(errors="replace")) == tokens_of(exp.read_text(errors="replace"))
            res["status"] = "ok" if ok else "mismatch"
            if not ok:
                res["detail"] = "oracle -E output:\n" + Path(out).read_text(errors="replace")[-1500:]
            return res
        stdin_text = (path.parent / meta["STDIN"]).read_text() if meta.get("STDIN") else None
        env = dict(os.environ, TZ="UTC")
        rc, so, se = run([out] + shlex.split(meta.get("ARGS", "")), cwd=tmp, timeout=int(meta.get("TIMEOUT", "10")), input_text=stdin_text, env=env)
        exp_file = path.with_suffix(".expected")
        exp = exp_file.read_text(errors="replace") if exp_file.exists() else ""
        if so == exp and rc == int(meta.get("EXIT", "0")):
            res["status"] = "ok"
        else:
            res["status"] = "mismatch"
            res["detail"] = "oracle exit %d (expected %s)\n--- oracle stdout\n%s\n--- expected\n%s" % (rc, meta.get("EXIT", "0"), so[-1200:], exp[-1200:])
    return res


def collect(paths: list) -> list:
    out = []
    for p in paths:
        p = Path(p)
        if not p.is_absolute():
            p = (ROOT / p) if (ROOT / p).exists() else Path.cwd() / p
        if p.is_file() and p.suffix == ".c":
            out.append(p)
        elif p.is_dir():
            out += [q for q in sorted(p.rglob("*.c")) if "aux" not in q.relative_to(TESTS).parts]
    return out


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--oracle", default="auto", choices=["auto", "gcc", "clang"])
    ap.add_argument("--json-out", default="")
    ap.add_argument("paths", nargs="+")
    a = ap.parse_args()
    results = [validate_one(p, a.oracle) for p in collect(a.paths)]
    counts = {}
    for r in results:
        counts[r["status"]] = counts.get(r["status"], 0) + 1
        if r["status"] in ("mismatch", "oracle_accepts"):
            print("%-15s %s\n    %s" % (r["status"].upper(), r["id"], r.get("detail", "").replace("\n", "\n    ")))
    print(json.dumps({"total": len(results), "counts": counts}))
    if a.json_out:
        Path(a.json_out).write_text(json.dumps(results, indent=1))
    return 1 if counts.get("mismatch", 0) or counts.get("oracle_accepts", 0) else 0


if __name__ == "__main__":
    sys.exit(main())
