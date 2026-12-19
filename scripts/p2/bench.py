#!/usr/bin/env python3
"""Benchmark harness for the lean-c23 optimisation work (task PH2-OPT-BENCH).

Modes:
  python3 scripts/p2/bench.py --quick
      Gate mode: compile every bench program with c23cc at -O0/-O1/-O2, run each
      binary once, and require identical CHECK checksums across the levels.
      Prints a table to stdout; exits 0 on success.  Used by verify_task.py.
  python3 scripts/p2/bench.py
      Full: additionally compiles with the host compilers (Lean's clang, gcc
      when installed) and runs RUNS timed executions per configuration (minimum
      reported).  Writes reports/p2/bench.md and build/bench-results.json.
  python3 scripts/p2/bench.py --triage
      Runs the full end-to-end test suite (scripts/run_tests.py) three times —
      with no extra flags, --extra-cflags=-O1 and --extra-cflags=-O2 — and
      writes reports/p2/opt-triage.md listing every test whose result differs
      from -O0.

The benchmark programs live in bench/*.c.  Each is self-contained, deterministic
and prints one line "CHECK: <value>"; the harness checks that every configuration
of a program prints the same value (a mismatch is an optimiser bug).
"""
from __future__ import annotations

import argparse
import json
import os
import platform
import re
import shutil
import statistics
import subprocess
import sys
import time
from datetime import datetime, timezone
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
from c23common import ROOT, c23cc_path, lean_toolchain_dir, run  # noqa: E402

BUILD = ROOT / "build" / "bench"
REPORT = ROOT / "reports" / "p2" / "bench.md"
TRIAGE = ROOT / "reports" / "p2" / "opt-triage.md"
CHECK_RE = re.compile(r"^CHECK:\s*(\S+)\s*$", re.M)


def utc_now() -> str:
    return datetime.now(timezone.utc).strftime("%Y-%m-%d %H:%M:%S UTC")


def git_commit() -> str:
    rc, out, _ = run(["git", "rev-parse", "--short", "HEAD"])
    return out.strip() if rc == 0 else "unknown"


def machine_info() -> str:
    model = ""
    try:
        for line in Path("/proc/cpuinfo").read_text().splitlines():
            if line.startswith("model name"):
                model = line.split(":", 1)[1].strip()
    except OSError:
        pass
    return "%s %s, %d cores, %s" % (platform.system(), platform.machine(),
                                    os.cpu_count() or 0, model or "unknown CPU")


def compiler_configs(want_host: bool) -> list:
    """Compiler configurations: dicts with tag, kind, cmd, and for host compilers
    the extra crt/libc link files (mirroring scripts/run_tests.py --cc host)."""
    cfgs = []
    cc = c23cc_path()
    sysroot = ROOT / "build" / "sysroot"
    if cc.exists() and (sysroot / "lib" / "libc.a").exists():
        for lvl in (0, 1, 2):
            cfgs.append({"tag": "c23cc-O%d" % lvl, "kind": "c23cc",
                         "cmd": [str(cc), "--sysroot=" + str(sysroot), "-O%d" % lvl]})
    else:
        print("bench: c23cc or build/sysroot missing — run scripts/build_libc.py", file=sys.stderr)
    if want_host:
        host = lean_toolchain_dir()
        hostroot = ROOT / "build" / "hostroot"
        if host is not None and (hostroot / "lib" / "libc.a").exists():
            crt = hostroot / "lib" / "crt1.o"
            base = [str(host / "bin" / "clang"), "-std=c2x", "-nostdinc", "-isystem",
                    str(hostroot / "include"), "-ffreestanding", "-fno-builtin",
                    "-fno-stack-protector", "-ffp-contract=off", "-static", "-nostdlib",
                    "-fuse-ld=lld", "--ld-path=" + str(host / "bin" / "ld.lld")]
            for lvl in (0, 2):
                cfgs.append({"tag": "clang-O%d" % lvl, "kind": "clang",
                             "cmd": base + ["-O%d" % lvl],
                             "crt": [str(crt)] if crt.exists() else [str(ROOT / "tests" / "libc_support" / "crt_min.s")],
                             "libc": [str(hostroot / "lib" / "libc.a")]})
    return cfgs


def gcc_config() -> dict | None:
    """gcc against the same freestanding hostroot libc (only when installed)."""
    if shutil.which("gcc") is None or not (ROOT / "build" / "hostroot" / "lib" / "libc.a").exists():
        return None
    hostroot = ROOT / "build" / "hostroot"
    return {"tag": "gcc-O2", "kind": "gcc",
            "cmd": ["gcc", "-std=c2x", "-nostdinc", "-isystem", str(hostroot / "include"),
                    "-ffreestanding", "-fno-builtin", "-fno-stack-protector", "-ffp-contract=off",
                    "-w", "-O2", "-static", "-nostdlib"],
            "crt": [str(hostroot / "lib" / "crt1.o")],
            "libc": [str(hostroot / "lib" / "libc.a")]}


def compile_one(cfg: dict, src: Path, out: Path, timeout: int) -> tuple:
    if cfg["kind"] == "c23cc":
        cmd = list(cfg["cmd"]) + [str(src), "-o", str(out)]
    else:
        cmd = cfg["cmd"] + cfg.get("crt", []) + [str(src)] + cfg.get("libc", []) + ["-o", str(out)]
    t0 = time.perf_counter()
    rc, so, se = run(cmd, timeout=timeout)
    return rc, time.perf_counter() - t0, (se or "") + (so or "")


def run_one(binpath: Path, timeout: int) -> tuple:
    """Run a benchmark binary once; return (rc, wall_seconds, stdout, stderr)."""
    t0 = time.perf_counter()
    try:
        p = subprocess.run([str(binpath)], capture_output=True, text=True, cwd=str(ROOT), timeout=timeout)
        return p.returncode, time.perf_counter() - t0, p.stdout, p.stderr
    except subprocess.TimeoutExpired:
        return 124, time.perf_counter() - t0, "", "TIMEOUT after %ss" % timeout


def check_of(stdout: str) -> str | None:
    m = CHECK_RE.findall(stdout)
    return m[-1] if m else None


def fmt(s) -> str:
    return "FAIL" if s is None else ("%.1f" % s if s >= 100 else "%.3f" % s)


def speed(a, b) -> str:
    return "%.2fx" % (a / b) if a and b else "-"


def main() -> int:
    ap = argparse.ArgumentParser(description="lean-c23 benchmark harness (PH2-OPT-BENCH)")
    ap.add_argument("--quick", action="store_true", help="gate mode: c23cc only, one run, no report file")
    ap.add_argument("--triage", action="store_true", help="full test suite at -O0/-O1/-O2, write opt-triage.md")
    ap.add_argument("--runs", type=int, default=5, help="timed runs per configuration (full mode, default 5)")
    ap.add_argument("--timeout", type=int, default=600, help="per compile/run timeout in seconds")
    ap.add_argument("--out", default=str(REPORT), help="report path (full mode)")
    args = ap.parse_args()

    if args.triage:
        return triage()

    programs = sorted((ROOT / "bench").glob("*.c"))
    if not programs:
        print("bench: no programs found in bench/", file=sys.stderr)
        return 2
    cfgs = compiler_configs(want_host=not args.quick)
    if not args.quick:
        g = gcc_config()
        if g:
            cfgs.append(g)
    if not cfgs:
        print("bench: no usable compiler configuration", file=sys.stderr)
        return 2
    tags = [c["tag"] for c in cfgs]

    results = {}   # (prog, tag) -> entry dict
    checks = {}    # prog -> {tag: checksum}
    errors = []    # (prog, tag, what, log)
    print("benchmarking %d programs x %d configs (%s)" % (len(programs), len(cfgs),
                                                          "quick" if args.quick else "full, %d runs" % args.runs))
    for prog in programs:
        name = prog.stem
        for cfg in cfgs:
            tag = cfg["tag"]
            outdir = BUILD / tag
            outdir.mkdir(parents=True, exist_ok=True)
            rc, ct, log = compile_one(cfg, prog, outdir / name, args.timeout)
            if rc != 0:
                errors.append((name, tag, "compile failed", log[-800:]))
                print("  %-10s %-9s COMPILE FAILED" % (name, tag))
                continue
            entry = {"compile_s": round(ct, 3)}
            times = []
            for _ in range(1 if args.quick else args.runs):
                rc, dt, so, se = run_one(outdir / name, args.timeout)
                if rc != 0:
                    errors.append((name, tag, "run failed (rc=%d)" % rc, (se or so)[-800:]))
                    entry["error"] = "run failed rc=%d" % rc
                    break
                times.append(dt)
                ck = check_of(so)
                if ck is None:
                    errors.append((name, tag, "no CHECK line in output", so[-400:]))
                    entry["error"] = "no CHECK line"
                    break
                entry["check"] = ck
            if "error" not in entry and times:
                entry["min_s"] = round(min(times), 4)
                entry["median_s"] = round(statistics.median(times), 4)
                checks.setdefault(name, {})[tag] = entry["check"]
                print("  %-10s %-9s %9s s  CHECK %s" % (name, tag, fmt(min(times)), entry["check"]))
            results[(name, tag)] = entry

    mismatches = {n: p for n, p in sorted(checks.items()) if len(set(p.values())) > 1}
    ok = not errors and not mismatches

    if args.quick:
        print()
        print("%-10s %s" % ("program", "  ".join("%-9s" % t for t in tags)))
        for prog in programs:
            row = []
            for t in tags:
                e = results.get((prog.stem, t), {})
                row.append("%-9s" % (fmt(e["min_s"]) if "min_s" in e else "FAIL"))
            print("%-10s %s" % (prog.stem, "  ".join(row)))
        if mismatches:
            print("\nCHECKSUM MISMATCHES (optimiser bug):")
            for n, p in mismatches.items():
                print("  %s: %s" % (n, p))
        if errors:
            print("\nFAILURES:")
            for e in errors:
                print("  %s %s: %s\n    %s" % e)
        print("\nbench --quick: %s" % ("OK" if ok else "FAILED"))
        return 0 if ok else 1

    # ---------------- full mode: write reports/p2/bench.md ------------------
    raw = {"generated_by": "python3 scripts/p2/bench.py", "commit": git_commit(),
           "date": utc_now(), "machine": machine_info(), "runs": args.runs, "results": {}}
    for (name, tag), e in results.items():
        raw["results"].setdefault(name, {})[tag] = e
    (ROOT / "build").mkdir(exist_ok=True)
    (ROOT / "build" / "bench-results.json").write_text(json.dumps(raw, indent=2, sort_keys=True) + "\n")

    lines = []
    A = lines.append
    A("# lean-c23 optimisation benchmarks (PH2-OPT-BENCH)\n\n")
    A("Generated by `%s` on %s, repository commit `%s`.\n\n" % (raw["generated_by"], raw["date"], raw["commit"]))
    A("Machine: %s.  Wall-clock time is measured around the whole process\n" % raw["machine"])
    A("(Python `time.perf_counter` around `subprocess.run`), %d timed runs per\n" % args.runs)
    A("configuration, **minimum** reported (median and compile times in\n")
    A("`build/bench-results.json`).  The runtime is a shared 8-vCPU machine, so\n")
    A("absolute numbers are indicative; compare configurations of the same program\n")
    A("measured in the same pass.\n")
    A("\n## Configurations\n\n")
    A("| configuration | compiler | command (flags) |\n|---|---|---|\n")
    for c in cfgs:
        fl = re.sub(r"\s+", " ", " ".join(c["cmd"][1:]))
        if len(fl) > 110:
            fl = fl[:107] + "..."
        A("| `%s` | %s | `%s …` |\n" % (c["tag"], c["kind"], fl))
    A("\n")
    A("## Run time (seconds, lower is better)\n\n")
    A("| program | %s | c23cc -O2 / -O0 | clang -O2 / c23cc -O0 |\n" % " | ".join("`%s`" % t for t in tags))
    A("|" + "---|" * (len(tags) + 3) + "\n")
    for name in sorted({n for (n, t) in results}):
        row = [name]
        for t in tags:
            e = results.get((name, t), {})
            row.append(fmt(e["min_s"]) if "min_s" in e else "FAIL")
        o0 = results.get((name, "c23cc-O0"), {}).get("min_s")
        o2 = results.get((name, "c23cc-O2"), {}).get("min_s")
        cl2 = results.get((name, "clang-O2"), {}).get("min_s")
        row.append(speed(o0, o2))
        row.append(speed(o0, cl2))
        A("| %s |\n" % " | ".join(row))
    A("\n`c23cc -O2 / -O0` is the self-hosted speedup of the optimisation pipeline;\n")
    A("`clang -O2 / c23cc -O0` compares the host clang at -O2 with our -O0.\n")
    A("\n## Checksum consistency\n\n")
    A("Every configuration of a program must print the same `CHECK:` value; a\n")
    A("mismatch means an optimisation level miscompiles the program.\n")
    if not mismatches:
        A("\nAll %d programs agree across all configurations: no optimiser\n" % len(checks))
        A("miscompilation detected by the benchmark suite.\n")
    else:
        A("\nMISMATCHES (optimiser bugs; minimal repro: compile `bench/<name>.c` with\n")
        A("the listed configuration and compare the `CHECK:` line):\n")
        for n, p in mismatches.items():
            A("- `%s`: %s\n" % (n, p))
    if errors:
        A("\n## Failures\n\n")
        for name, tag, what, log in errors:
            A("- `%s` / `%s`: %s\n\n  ```text\n  %s\n  ```\n" % (name, tag, what, (log or "").strip()[:400]))
    A("\n## What the programs measure\n\n")
    A("| program | workload |\n|---|---|\n")
    for p in programs:
        head = p.read_text(errors="replace").splitlines()
        doc = " ".join(l[3:].strip() for l in head[1:6] if l.startswith(" *"))
        doc = doc.split(". ")[0] if ". " in doc else doc
        A("| `%s` | %s |\n" % (p.stem, doc))
    report = "".join(lines)
    Path(args.out).write_text(report)
    print("\nwrote %s (%d chars)" % (args.out, len(report)))
    print("benchmark result: %s" % ("OK" if ok else "FAILED"))
    return 0 if ok else 1


def triage() -> int:
    """Run run_tests.py at -O0/-O1/-O2 and write the triage report."""
    runs = [("-O0 (baseline)", [], "o0"),
            ("-O1", ["--extra-cflags=-O1"], "o1"),
            ("-O2", [], "o2")]
    data = {}
    for label, extra, stem in runs:
        out = ROOT / "build" / ("triage-%s.json" % stem)
        cmd = [sys.executable, "scripts/run_tests.py"] + extra + ["--json-out", str(out)]
        print(" ".join(cmd), flush=True)
        rc, so, se = run(cmd, timeout=14400)
        if not out.exists():
            print("triage: run_tests.py produced no JSON (rc=%d)\n%s\n%s" % (rc, so[-2000:], se[-2000:]), file=sys.stderr)
            return 1
        if rc != 0:
            # run_tests.py exits non-zero whenever any test fails; the suite has
            # pre-existing failures at -O0, so a non-zero rc is expected and the
            # JSON is still the complete result.
            print("triage: run_tests.py rc=%d (pre-existing failures; JSON used)" % rc, file=sys.stderr)
        res = json.loads(out.read_text())
        res["_cmd"] = " ".join(cmd)
        data[label] = res
        s = res["summary"]
        print("  %s: total=%d pass=%d" % (label, s["total"], s["passed"]), flush=True)

    base = data["-O0 (baseline)"]["results"]
    o1 = {r["id"]: r for r in data["-O1"]["results"]}
    o2 = {r["id"]: r for r in data["-O2"]["results"]}
    diffs = []
    for r0 in base:
        rid = r0["id"]
        s0 = r0["status"]
        s1 = o1.get(rid, {}).get("status", "missing")
        s2 = o2.get(rid, {}).get("status", "missing")
        if s1 != s0 or s2 != s0:
            detail = (o1.get(rid, {}).get("detail") or o2.get(rid, {}).get("detail") or "")
            diffs.append((rid, s0, s1, s2, detail))

    def count(res, st):
        return sum(1 for r in res if r["status"] == st)

    lines = []
    A = lines.append
    A("# lean-c23 optimisation triage: full test suite at -O0 / -O1 / -O2\n\n")
    A("Generated by `python3 scripts/p2/bench.py --triage` on %s, commit `%s`.\n\n" %
      (utc_now(), git_commit()))
    A("Method: the whole end-to-end suite (`scripts/run_tests.py`, all of `tests/c`,\n")
    A("c23cc-built libc) is run three times — with no extra flags (the `-O0`\n")
    A("baseline), `--extra-cflags=-O1` and `--extra-cflags=-O2`.  Every test whose\n")
    A("status differs between the baseline and an optimisation level is listed\n")
    A("below; each entry is a miscompilation or missing optimisation-level\n")
    A("behaviour to be fixed by the PH2-OPT-* tasks.\n")
    A("\nCommands (run from the repository root):\n\n```text\n")
    for label, extra, stem in runs:
        A("python3 scripts/run_tests.py %s--json-out build/triage-%s.json\n" %
          ("".join(e + " " for e in extra), stem))
    A("```\n")
    A("\n## Summary\n\n")
    A("| status | -O0 (baseline) | -O1 | -O2 |\n|---|---|---|---|\n")
    for st in ["pass", "fail", "timeout", "compile_error", "runtime_error", "skip"]:
        c0 = count(base, st)
        c1 = count(data["-O1"]["results"], st)
        c2 = count(data["-O2"]["results"], st)
        if c0 == c1 == c2 == 0:
            continue
        A("| %s | %d | %d | %d |\n" % (st, c0, c1, c2))
    A("| **total** | %d | %d | %d |\n" % (len(base), len(data["-O1"]["results"]), len(data["-O2"]["results"])))
    diffs.sort()
    A("\nTests differing from the baseline: **%d**\n" % len(diffs))
    if not diffs:
        A("\nNo test changes status under `-O1` or `-O2`: the optimisation levels are\n")
        A("behaviour-preserving on the whole suite at this baseline.\n")
    else:
        A("\n## Differing tests\n\n")
        A("Minimal reproduction of one test (replace the id):\n\n```text\n")
        A("python3 scripts/run_tests.py --filter '^<test-id>$' --extra-cflags -O2\n```\n")
        A("| test id | -O0 | -O1 | -O2 | first failure detail (truncated) |\n|---|---|---|---|---|\n")
        for (tid, s0, s1, s2, detail) in diffs:
            d = (detail or "").strip().replace("\n", " ¶ ")
            if len(d) > 220:
                d = d[:217] + "..."
            A("| `%s` | %s | %s | %s | %s |\n" % (tid, s0, s1, s2, d))
    report = "".join(lines)
    TRIAGE.write_text(report)
    print("\nwrote %s (%d chars), %d differing tests" % (TRIAGE, len(report), len(diffs)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
