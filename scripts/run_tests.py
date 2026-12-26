#!/usr/bin/env python3
"""End-to-end C test runner. LOCKED (Leader-owned).

Test files: tests/c/<suite...>/<name>.c with a metadata header of `// KEY: value` lines:
  FEATURES: <catalog ids>           (space separated; see spec/catalog/*.json)
  MODE: run | compile | compile-fail | pp      (default run)
  EXIT: <n>                         (expected exit status for run mode, default 0)
  ARGS: <args>                      STDIN: <file relative to the test>
  FILES: <extra .c files relative to the test, linked together>
  ORACLE: any | gcc | clang | none  (for validate_tests.py; default any)
  TIMEOUT: <seconds>                SKIP-HOST: <reason>   (skip in --cc host mode)
  CFLAGS: <flags>                   extra compiler flags (shlex-split; may repeat, values concatenated).
                                    --cc c23cc: appended to the c23cc command line in every mode.
                                    --cc host / gcc: a `-std=...` flag replaces the default -std=c2x,
                                    the other flags are appended too.
  DIAG: <python regex>              (may repeat) every regex must match (re.search, re.M) the stderr of
                                    the compile step, in every mode (run: checked before running;
                                    compile-fail: checked after the expected failure). Otherwise the
                                    test fails with `missing diagnostic matching /<regex>/`.
  NODIAG: <python regex>            (may repeat) must NOT match that stderr; otherwise the test fails
                                    with `unexpected diagnostic matching /<regex>/`.
                                    DIAG / NODIAG are only checked with --cc c23cc.
Expected stdout: <name>.expected (missing file = empty output). MODE pp: <name>.i compared
token-wise with `c23cc -E` output.

Compilers (--cc):
  c23cc  (default) .lake/build/bin/c23cc --sysroot build/sysroot
  host   Lean's bundled clang + ld.lld, freestanding, against build/hostroot (our libc built by clang)
  gcc    system gcc + glibc (only meaningful for oracle validation of tests)

--extra-cflags "<flags>" (default: $C23_EXTRA_CFLAGS, else empty): shlex-split and appended to every c23cc
compile command, after the test's CFLAGS (e.g. --extra-cflags=-O2; `--extra-cflags -O2` also works).
When non-empty it is reported as "extra_cflags" in the summary.

Usage: run_tests.py [--suite lang/decl] [--filter REGEX] [--cc c23cc|host|gcc] [--libc sysroot|host]
                    [--extra-cflags FLAGS] [-j N] [--json-out F] [-v]
Exit status 0 iff every selected test passed (or was skipped).
"""
from __future__ import annotations

import argparse
import concurrent.futures as cf
import json
import os
import re
import shlex
import shutil
import sys
import tempfile
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from c23common import ROOT, c23cc_path, lean_toolchain_dir, run, write_json  # noqa: E402

TESTS = ROOT / "tests" / "c"
META_RE = re.compile(r"^\s*//\s*([A-Z][A-Z-]*)\s*:\s*(.*?)\s*$")


def parse_meta(path: Path) -> dict:
    meta = {"FEATURES": [], "MODE": "run", "EXIT": "0", "ORACLE": "any", "TIMEOUT": "10"}
    for line in path.read_text(errors="replace").splitlines()[:40]:
        m = META_RE.match(line)
        if not m:
            continue
        k, v = m.group(1), m.group(2)
        if k == "FEATURES":
            meta["FEATURES"] = meta["FEATURES"] + v.split()
        elif k == "CFLAGS":
            # may repeat: values are concatenated (split later with split_flags)
            meta["CFLAGS"] = (meta["CFLAGS"] + " " + v).strip() if "CFLAGS" in meta else v
        elif k in ("DIAG", "NODIAG"):
            meta[k] = meta.get(k, []) + [v]
        else:
            meta[k] = v
    return meta


def split_flags(s: str) -> list:
    """shlex-split a flags string (falls back to whitespace splitting on unbalanced quotes)."""
    try:
        return shlex.split(s or "")
    except ValueError:
        return (s or "").split()


def check_diags(meta: dict, stderr: str):
    """DIAG / NODIAG check of the compile step's stderr: None if ok, else a failure detail."""
    tail = "\n--- stderr\n" + stderr[-1500:]
    for rx in meta.get("DIAG", []):
        try:
            found = re.search(rx, stderr, re.M) is not None
        except re.error as e:
            return "invalid DIAG regex /%s/: %s" % (rx, e)
        if not found:
            return "missing diagnostic matching /%s/%s" % (rx, tail)
    for rx in meta.get("NODIAG", []):
        try:
            found = re.search(rx, stderr, re.M) is not None
        except re.error as e:
            return "invalid NODIAG regex /%s/: %s" % (rx, e)
        if found:
            return "unexpected diagnostic matching /%s/%s" % (rx, tail)
    return None


def discover(suite: str = "", filt: str = "") -> list:
    base = TESTS / suite if suite else TESTS
    rx = re.compile(filt) if filt else None
    out = []
    for p in sorted(base.rglob("*.c")):
        rel = p.relative_to(TESTS)
        # helper translation units live in */aux/ directories and are not tests themselves
        if "aux" in rel.parts:
            continue
        tid = str(rel.with_suffix(""))
        if rx and not rx.search(tid):
            continue
        out.append((tid, p))
    return out


def tokens_of(text: str) -> list:
    """Crude C token splitter for comparing -E output (whitespace-insensitive)."""
    text = "\n".join(l for l in text.splitlines() if not l.lstrip().startswith("#"))
    pat = re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|[A-Za-z_][A-Za-z_0-9]*|\.?[0-9](?:[eEpP][+-]|[A-Za-z0-9_.\'])*'
                     r'|%:%:|\.\.\.|<<=|>>=|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||##|<:|:>|<%|%>|%:|::|[*/%+\-&|^]=|\S')
    return pat.findall(text)


class Compiler:
    def __init__(self, kind: str, libc: str = "sysroot", extra_cflags: str = ""):
        self.kind = kind
        self.libc = libc
        self.extra = split_flags(extra_cflags)  # --extra-cflags (c23cc only)
        self.tc = lean_toolchain_dir()

    def available(self) -> tuple:
        if self.kind == "c23cc":
            if self.libc == "host" and not (ROOT / "build" / "hostroot" / "lib" / "libc.a").exists():
                return (False, "--libc host needs build/hostroot (python3 scripts/build_libc.py --cc host)")
            return (c23cc_path().exists(), "c23cc not built (lake build)")
        if self.kind == "host":
            ok = self.tc is not None and (ROOT / "build" / "hostroot" / "include").exists()
            return (ok, "host libc not built (python3 scripts/build_libc.py --cc host)")
        if self.kind == "gcc":
            return (shutil.which("gcc") is not None, "gcc not installed")
        return (False, "unknown compiler")

    def compile_cmd(self, srcs: list, out: str, mode: str, cflags: list = None) -> list:
        cflags = list(cflags or [])
        if self.kind == "c23cc":
            # --libc host: c23cc compiles the test, links the clang-built libc (build/hostroot)
            root = "hostroot" if self.libc == "host" else "sysroot"
            cmd = [str(c23cc_path()), "--sysroot=" + str(ROOT / "build" / root)]
            tail = cflags + self.extra  # test CFLAGS, then --extra-cflags
            if mode == "pp":
                return cmd + ["-E"] + srcs + ["-o", out] + tail
            if mode in ("compile", "compile-fail"):
                return cmd + ["-fsyntax-only"] + srcs + tail
            return cmd + srcs + ["-o", out] + tail
        # host / gcc: a -std= flag in CFLAGS replaces the default -std=c2x; the other flags are appended
        std = [f for f in cflags if f.startswith("-std=")]
        rest = [f for f in cflags if not f.startswith("-std=")]
        std_flag = std[-1] if std else "-std=c2x"
        if self.kind == "host":
            hr = ROOT / "build" / "hostroot"
            clang = str(self.tc / "bin" / "clang")
            base = [clang, std_flag, "-nostdinc", "-isystem", str(hr / "include"), "-ffreestanding",
                    "-fno-builtin", "-fno-stack-protector", "-fno-pic", "-w"]
            if mode == "pp":
                return base + ["-E", "-P"] + srcs + ["-o", out] + rest
            if mode in ("compile", "compile-fail"):
                return base + ["-fsyntax-only"] + srcs + rest
            crt = hr / "lib" / "crt1.o"
            crt_args = [str(crt)] if crt.exists() else [str(ROOT / "tests" / "libc_support" / "crt_min.s")]
            return base + ["-static", "-nostdlib", "-fuse-ld=lld", "--ld-path=" + str(self.tc / "bin" / "ld.lld")] + \
                crt_args + srcs + ([str(hr / "lib" / "libc.a")] if (hr / "lib" / "libc.a").exists() else []) + \
                ["-o", out] + rest
        # gcc + glibc
        base = ["gcc", std_flag, "-w", "-fno-builtin"]
        if mode == "pp":
            return base + ["-E", "-P"] + srcs + ["-o", out] + rest
        if mode in ("compile", "compile-fail"):
            return base + ["-fsyntax-only"] + srcs + rest
        return base + srcs + ["-o", out, "-lm"] + rest


def run_one(comp: Compiler, tid: str, path: Path, tmpdir: str) -> dict:
    meta = parse_meta(path)
    mode = meta["MODE"]
    res = {"id": tid, "features": meta["FEATURES"], "mode": mode}
    if comp.kind == "host" and "SKIP-HOST" in meta:
        res["status"] = "skip"
        res["detail"] = meta["SKIP-HOST"]
        return res
    srcs = [str(path)] + [str(path.parent / f) for f in meta.get("FILES", "").split()]
    work = Path(tempfile.mkdtemp(dir=tmpdir))
    out = str(work / ("out.i" if mode == "pp" else "out.s" if mode == "compile" else "a.out"))
    t0 = time.time()
    rc, so, se = run(comp.compile_cmd(srcs, out, mode, split_flags(meta.get("CFLAGS", ""))),
                     cwd=str(path.parent), timeout=120)
    res["compile_ms"] = int((time.time() - t0) * 1000)
    # DIAG / NODIAG: only meaningful for our own compiler's diagnostics
    check = comp.kind == "c23cc" and (meta.get("DIAG") or meta.get("NODIAG"))
    if mode == "compile-fail":
        res["status"] = "pass" if rc != 0 and rc != 124 else "fail"
        if rc == 0:
            res["detail"] = "compiled successfully but a diagnostic was required"
        elif res["status"] == "pass" and check:
            bad = check_diags(meta, se)
            if bad:
                res["status"] = "fail"
                res["detail"] = bad
        return res
    if rc != 0:
        res["status"] = "compile_error"
        res["detail"] = (se or so)[-2000:]
        return res
    if check:
        bad = check_diags(meta, se)
        if bad:
            res["status"] = "fail"
            res["detail"] = bad
            return res
    if mode == "compile":
        res["status"] = "pass"
        return res
    if mode == "pp":
        exp_file = path.with_suffix(".i")
        got = Path(out).read_text(errors="replace")
        exp = exp_file.read_text(errors="replace") if exp_file.exists() else ""
        if tokens_of(got) == tokens_of(exp):
            res["status"] = "pass"
        else:
            res["status"] = "fail"
            res["detail"] = "preprocessed token mismatch\n--- expected\n%s\n--- got\n%s" % (exp[-1500:], got[-1500:])
        return res
    stdin_text = None
    if meta.get("STDIN"):
        stdin_text = (path.parent / meta["STDIN"]).read_text(errors="replace")
    args = shlex.split(meta.get("ARGS", ""))
    t1 = time.time()
    rc, so, se = run([out] + args, cwd=str(work), timeout=int(meta.get("TIMEOUT", "10")), input_text=stdin_text)
    res["run_ms"] = int((time.time() - t1) * 1000)
    exp_out_file = path.with_suffix(".expected")
    exp_out = exp_out_file.read_text(errors="replace") if exp_out_file.exists() else ""
    exp_rc = int(meta.get("EXIT", "0"))
    if rc == 124:
        res["status"] = "timeout"
    elif (rc < 0 and exp_rc >= 0) or (rc >= 128 and exp_rc < 128):
        res["status"] = "runtime_error"
        res["detail"] = "signal/exit %d; stderr: %s" % (rc, se[-500:])
    elif so == exp_out and rc == exp_rc:
        res["status"] = "pass"
    else:
        res["status"] = "fail"
        res["detail"] = "exit %d (expected %d)\n--- expected stdout\n%s\n--- got stdout\n%s" % (rc, exp_rc, exp_out[-1500:], so[-1500:])
    shutil.rmtree(work, ignore_errors=True)
    return res


def _restore_default_signals() -> None:
    """Test programs must start with SIGINT/SIGQUIT at SIG_DFL.  A runner launched in the background
    (`cmd &` in a non-interactive shell, nohup) inherits them ignored, and an ignored disposition survives
    exec (FIX-P2-MAN11).  Installing a Python handler instead is enough: handlers reset to SIG_DFL on exec."""
    import signal
    if signal.getsignal(signal.SIGINT) == signal.SIG_IGN:
        signal.signal(signal.SIGINT, signal.default_int_handler)
    if signal.getsignal(signal.SIGQUIT) == signal.SIG_IGN:
        signal.signal(signal.SIGQUIT, lambda *_: None)


def main() -> int:
    _restore_default_signals()
    ap = argparse.ArgumentParser()
    ap.add_argument("--suite", default="")
    ap.add_argument("--filter", default="")
    ap.add_argument("--cc", default="c23cc", choices=["c23cc", "host", "gcc"])
    ap.add_argument("--libc", default="sysroot", choices=["sysroot", "host"],
                    help="with --cc c23cc: link against build/sysroot (c23cc-built libc, default) or build/hostroot "
                         "(clang-built libc: hybrid mode used by Wave-4 gates)")
    # shared runtime (ops 2026-12-15): 2 parallel tests by default; override with -j or C23_JOBS
    ap.add_argument("-j", type=int, default=int(os.environ.get("C23_JOBS", "2")))
    ap.add_argument("--extra-cflags", default=os.environ.get("C23_EXTRA_CFLAGS", ""),
                    help="flags appended to every c23cc compile command, after the test's CFLAGS "
                         "(default: $C23_EXTRA_CFLAGS)")
    ap.add_argument("--json-out", default="")
    ap.add_argument("-v", action="store_true")
    # `--extra-cflags -O1`: argparse would take "-O1" for an option, so glue the value to the flag
    argv, i = [], 0
    raw = sys.argv[1:]
    while i < len(raw):
        if raw[i] == "--extra-cflags" and i + 1 < len(raw):
            argv.append("--extra-cflags=" + raw[i + 1])
            i += 2
        else:
            argv.append(raw[i])
            i += 1
    a = ap.parse_args(argv)
    comp = Compiler(a.cc, a.libc, a.extra_cflags)
    ok, why = comp.available()
    if not ok:
        print("run_tests: compiler unavailable: " + why, file=sys.stderr)
        return 2
    tests = discover(a.suite, a.filter)
    results = []
    with tempfile.TemporaryDirectory(prefix="c23tests-") as tmp:
        with cf.ThreadPoolExecutor(max_workers=a.j) as ex:
            futs = [ex.submit(run_one, comp, tid, p, tmp) for tid, p in tests]
            for f in futs:
                r = f.result()
                results.append(r)
                if a.v or r["status"] not in ("pass", "skip"):
                    line = "%-14s %s" % (r["status"].upper(), r["id"])
                    print(line)
                    if a.v and r.get("detail"):
                        print("    " + r["detail"].replace("\n", "\n    ")[:3000])
    counts = {}
    for r in results:
        counts[r["status"]] = counts.get(r["status"], 0) + 1
    summary = {"cc": a.cc, "libc": a.libc, "suite": a.suite, "filter": a.filter}
    if a.extra_cflags.strip():
        summary["extra_cflags"] = a.extra_cflags
    summary.update({"total": len(results), "counts": counts, "passed": counts.get("pass", 0)})
    print(json.dumps(summary))
    if a.json_out:
        write_json(Path(a.json_out), {"summary": summary, "results": results})
    bad = len(results) - counts.get("pass", 0) - counts.get("skip", 0)
    return 0 if bad == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
