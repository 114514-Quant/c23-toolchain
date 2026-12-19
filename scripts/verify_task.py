#!/usr/bin/env python3
"""Automatic acceptance gate for one task of tasks_manifest.json. LOCKED (Leader-owned).

  python3 scripts/verify_task.py --task W2-PEXPR            # full gate (run before submit)
  python3 scripts/verify_task.py --task W2-PEXPR --fast     # build/ownership/locks/audit/unit/obligations only

Checks (each reported in the JSON summary; the task passes iff all applicable checks pass):
  ownership   files changed vs origin/main (committed + uncommitted) ⊆ owned_files
  locks       every file in specs.lock.json unchanged
  audit       scripts/audit_lean.py (no sorry/axiom/native_decide/IO.Process/...)
  build       `lake build` (default targets) succeeds
  unit        `c23-unit --group G` for each manifest unit group: impl tasks need 0 failures;
              tests tasks need ≥ min_unit_cases cases in each group
  obligations `Obligations/<TASK>.lean` elaborates; axioms ⊆ {propext, Classical.choice, Quot.sound, Lean.ofReduceBool}
  tests_lint  (tests tasks) scripts/lint_tests.py --min <min_tests> <test_dirs>
  oracle      (tests tasks) scripts/validate_tests.py <test_dirs> has no mismatches
  libc_host   (libc tasks) build libc with clang, run host-mode suites, pass ratio ≥ min_pass
  e2e         (impl tasks with e2e) build libc with c23cc (if sources exist), run suites, ratio ≥ min_pass.
              Entry format {"suite": S, "min_pass": r, "cflags": "<flags>"}; the optional cflags are passed as
              `run_tests.py --extra-cflags <flags>` and appear in the check name: `e2e:std/c11[-std=c11]`
  ratchet     every test listed in reports/ratchet.json still passes with c23cc ("c23cc": c23cc-built libc;
              "c23cc_hostlibc": hybrid mode, c23cc tests + clang-built libc)
  ratchet_flags  "ratchet_flags": ["-O1", "-O2", ...]: for each flag string F, every test of
              reports/ratchet.json["c23cc"] still passes with `run_tests.py --extra-cflags F` (c23cc-built libc);
              check `ratchet_flags:<F>`, detail lists up to 50 regressions. Runs after `ratchet`.
  cmd         "cmds": [{"name": N, "cmd": ["python3", "scripts/x.py", ...], "timeout": 1800}]: each command,
              run in the repository root (timeout default 1800 s), exits 0; check `cmd:<N>`, detail = last
              2000 chars of stdout+stderr on failure, last output line on success
  texinfo     "texinfo": true: `makeinfo --no-split -o build/doccheck.info doc/c23.texi` exits 0 and prints no
              line containing `warning:`; every owned doc/*.texi other than doc/c23.texi that no `@include` line
              of doc/c23.texi names is checked standalone through a generated wrapper build/doccheck-<name>.texi
              (`makeinfo --no-split --no-validate`, same condition). PASS (skipped) if makeinfo is not installed.
The ratchet_flags / cmd / texinfo checks are full-gate only (not run with --fast); a check is skipped when its
manifest field is absent. run_tests.py is always invoked with an explicit --extra-cflags (empty unless the
check sets flags), so $C23_EXTRA_CFLAGS never leaks into the gate.
  e2e_fix     (Wave 4) listed tests run in hybrid mode; a test is fixed when it passes or its failure no longer
              matches `forbid`; ratio of fixed tests ≥ min_ok
  libc_fix    (Wave 4) listed libc sources compiled by c23cc no longer fail with an error matching `forbid`
  report      (Wave 4 triage) the report file exists, has ≥ min_chars characters and mentions every listed test id
  lean_proof  (Wave 5) proof file elaborates, ≥ min_theorems theorems with `#print axioms` ⊆ allowed, no sorry,
              mentions every listed identifier
  asm_cov     (Wave 5) every .s file in dir assembles with GNU as; ≥ min_insns instructions; REPORT.md present;
              info: .text bytes equal between GNU as and c23cc
Exit 0 iff ok. The last line of output is the JSON summary.
"""
from __future__ import annotations

import argparse
import json
import re
import shlex
import shutil
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from c23common import ROOT, c23cc_path, expand_owned, is_owned, load_manifest, run  # noqa: E402

ALLOWED_AXIOMS = {"propext", "Classical.choice", "Quot.sound", "Lean.ofReduceBool"}


def changed_files(base: str) -> list:
    files = set()
    rc, out, _ = run(["git", "rev-parse", "--verify", base])
    if rc == 0:
        rc, out, _ = run(["git", "diff", "--name-only", base])
        files |= {l for l in out.splitlines() if l}
    rc, out, _ = run(["git", "status", "--porcelain", "--untracked-files=all"])
    for l in out.splitlines():
        if len(l) > 3:
            f = l[3:]
            if " -> " in f:
                f = f.split(" -> ", 1)[1]
            files.add(f.strip('"'))
    ignore = (".lake/", "build/", "receipt-", "snapshot-", "__pycache__/", ".integrate-", ".verify-")
    return sorted(f for f in files if not f.startswith(ignore) and "__pycache__" not in f)


def flag_tag(flags: str) -> str:
    """File-name-safe rendering of a compiler flags string."""
    return re.sub(r"[^A-Za-z0-9_.=+-]+", "_", flags).strip("_") or "none"


def suite_ratio(cc: str, suite: str, cflags: str = "") -> tuple:
    tag = suite.replace("/", "_") + ("-" + flag_tag(cflags) if cflags else "")
    out = ROOT / "build" / ("e2e-%s-%s.json" % (cc, tag))
    if cflags and out.exists():
        out.unlink()
    run([sys.executable, "scripts/run_tests.py", "--cc", cc, "--suite", suite, "--extra-cflags=" + cflags,
         "--json-out", str(out)], timeout=7200)
    if not out.exists():
        return 0.0, {"error": "runner produced no output"}
    data = json.loads(out.read_text())
    s = data["summary"]
    total = max(1, s["total"] - s["counts"].get("skip", 0))
    return s["passed"] / total, s


def e2e_check_name(req: dict) -> str:
    return "e2e:%s%s" % (req["suite"], "[%s]" % req["cflags"] if req.get("cflags") else "")


FILTER_CHUNK_BYTES = 60000  # one --filter argument; the kernel limit per argv string is 131072 (MAX_ARG_STRLEN)


def run_tests_ids(ids: list, out: Path, args: list, timeout: int = 7200) -> None:
    """Run scripts/run_tests.py on exactly `ids` (plus `args`), splitting the id list so that no single --filter
    argument exceeds FILTER_CHUNK_BYTES, and merge the per-chunk results into `out` ({"results": [...]}).
    `out` is left absent when any chunk produced no JSON (callers treat that as "nothing passed")."""
    if out.exists():
        out.unlink()
    chunks, cur, size = [], [], 0
    for i in ids:
        e = re.escape(i)
        if cur and size + len(e) + 1 > FILTER_CHUNK_BYTES:
            chunks.append(cur)
            cur, size = [], 0
        cur.append(e)
        size += len(e) + 1
    if cur:
        chunks.append(cur)
    results = []
    for k, ch in enumerate(chunks):
        part = out.with_name("%s.part%d.json" % (out.stem, k))
        if part.exists():
            part.unlink()
        run([sys.executable, "scripts/run_tests.py", "--filter", "^(" + "|".join(ch) + ")$"] + list(args)
            + ["--json-out", str(part)], timeout=timeout)
        if not part.exists():
            return
        results += json.loads(part.read_text()).get("results", [])
        part.unlink()
    out.write_text(json.dumps({"results": results}))


def ratchet_c23cc_ids() -> list:
    rf = ROOT / "reports" / "ratchet.json"
    return json.loads(rf.read_text()).get("c23cc", []) if rf.exists() else []


def ratchet_regressions(ids: list, out: Path, extra_cflags: str = "") -> list:
    """Run the given test ids with c23cc + c23cc-built libc; return the ids that do not pass."""
    run_tests_ids(ids, out, ["--extra-cflags=" + extra_cflags])
    res = json.loads(out.read_text())["results"] if out.exists() else []
    passing = {r["id"] for r in res if r["status"] == "pass"}
    return [i for i in ids if i not in passing]


def check_ratchet_flags(t: dict, add) -> None:
    """Manifest field "ratchet_flags": ["-O1", ...]: the c23cc ratchet must hold with each extra flag string."""
    flag_sets = t.get("ratchet_flags") or []
    if not flag_sets:
        return
    ids = ratchet_c23cc_ids()
    for flags in flag_sets:
        name = "ratchet_flags:%s" % flags
        if not ids:
            add(name, True, {"ratchet_tests": 0, "note": "reports/ratchet.json lists no c23cc tests"})
            continue
        regress = ratchet_regressions(ids, ROOT / "build" / ("ratchet-flags-%s.json" % flag_tag(flags)), flags)
        add(name, not regress, {"ratchet_tests": len(ids), "extra_cflags": flags, "regressed": len(regress),
                                "regressions": regress[:50]})


def check_cmds(t: dict, add) -> None:
    """Manifest field "cmds": [{"name": N, "cmd": [...], "timeout": 1800}]: each command must exit 0 (run in the repo root)."""
    for req in t.get("cmds", []):
        cmd = req["cmd"]
        if isinstance(cmd, str):
            cmd = shlex.split(cmd)
        name = "cmd:%s" % req.get("name", " ".join(cmd))
        rc, out, err = run(list(cmd), cwd=str(ROOT), timeout=req.get("timeout", 1800))
        log = (out or "") + ("\n" if out and not out.endswith("\n") else "") + (err or "")
        if rc == 0:
            lines = log.strip().splitlines()
            add(name, True, lines[-1] if lines else None)
        else:
            add(name, False, log[-2000:] if log.strip() else "exit status %d" % rc)


def _makeinfo_problem(rc: int, out: str, err: str):
    """None if a makeinfo run is clean (exit 0, no `warning:` line), else a failure record."""
    log = (out or "") + ("\n" if out and not out.endswith("\n") else "") + (err or "")
    warns = [l for l in log.splitlines() if "warning:" in l]
    if rc == 0 and not warns:
        return None
    return {"rc": rc, "warnings": warns[:20], "log": log[-1500:]}


def check_texinfo(t: dict, add) -> None:
    """Manifest field "texinfo": true: the manual builds without warnings; stray owned doc/*.texi build standalone."""
    if not t.get("texinfo"):
        return
    mk = shutil.which("makeinfo")
    if mk is None:
        add("texinfo", True, "makeinfo not installed; skipped")
        return
    (ROOT / "build").mkdir(parents=True, exist_ok=True)
    failed, checked = [], []
    rc, out, err = run([mk, "--no-split", "-o", "build/doccheck.info", "doc/c23.texi"], cwd=str(ROOT), timeout=1800)
    checked.append("doc/c23.texi")
    prob = _makeinfo_problem(rc, out, err)
    if prob:
        failed.append(dict(prob, file="doc/c23.texi"))
    main_texi = ROOT / "doc" / "c23.texi"
    included = set()
    if main_texi.exists():
        for line in main_texi.read_text(errors="replace").splitlines():
            m = re.match(r"\s*@include\s+(\S+)", line)
            if m:
                included.add(Path(m.group(1)).name)
    for f in expand_owned(t.get("owned_files", [])):
        if not (f.startswith("doc/") and f.endswith(".texi") and "/" not in f[len("doc/"):]):
            continue
        if f == "doc/c23.texi" or Path(f).name in included:
            continue
        stem = Path(f).stem
        wrapper = ROOT / "build" / ("doccheck-%s.texi" % stem)
        wrapper.write_text("\\input texinfo\n@setfilename doccheck.info\n@settitle doccheck\n@node Top\n"
                           "@top doccheck\n@include %s\n@bye\n" % (ROOT / f))
        rc, out, err = run([mk, "--no-split", "--no-validate", "-o", "build/doccheck-%s.info" % stem, str(wrapper)],
                           cwd=str(ROOT), timeout=1800)
        checked.append(f)
        prob = _makeinfo_problem(rc, out, err)
        if prob:
            failed.append(dict(prob, file=f))
    add("texinfo", not failed, {"checked": checked, "failed": failed} if failed else {"checked": checked})


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--task", required=True)
    ap.add_argument("--base-ref", default="origin/main")
    ap.add_argument("--fast", action="store_true")
    a = ap.parse_args()
    man = load_manifest()
    if a.task not in man:
        print(json.dumps({"task": a.task, "ok": False, "error": "unknown task id"}))
        return 2
    t = man[a.task]
    kind = t.get("kind", "impl")
    checks = []

    def add(name, ok, detail=None):
        checks.append({"check": name, "ok": bool(ok), "detail": detail})
        print("[%s] %s%s" % ("PASS" if ok else "FAIL", name, "" if detail is None else ": " + str(detail)[:2000]), flush=True)

    # ownership
    owned = t.get("owned_files", [])
    stray = [f for f in changed_files(a.base_ref) if not is_owned(f, owned)]
    add("ownership", not stray, {"not_owned_but_changed": stray} if stray else None)
    # locks
    rc, out, _ = run([sys.executable, "scripts/lock_specs.py", "--check"])
    add("locks", rc == 0, None if rc == 0 else out[-1500:])
    # audit
    rc, out, _ = run([sys.executable, "scripts/audit_lean.py"])
    add("audit", rc == 0, None if rc == 0 else out[-1500:])
    # build
    rc, out, err = run(["lake", "build"], timeout=3600)
    add("build", rc == 0, None if rc == 0 else (out + err)[-3000:])
    if rc != 0:
        print(json.dumps({"task": a.task, "ok": False, "checks": checks}))
        return 1
    # unit groups: entries {"group": g, "prefix": p, "min": n}; tests tasks need ≥ min cases with the
    # prefix (they may fail for now); impl tasks need ≥ min cases with the prefix and all passing.
    for u in t.get("unit", []):
        g, pfx, need = u["group"], u.get("prefix", ""), u.get("min", 1)
        rc, out, err = run([str(ROOT / ".lake/build/bin/c23-unit"), "--group", g, "-v"], timeout=1800)
        rows = []
        for l in out.splitlines():
            if l.startswith('{"group"'):
                try:
                    rows.append(json.loads(l))
                except Exception:
                    pass
        mine = [r for r in rows if r.get("case", "").startswith(pfx)]
        failed = [r for r in mine if not r.get("ok")]
        name = "unit:%s:%s" % (g, pfx or "*")
        if kind == "tests":
            add(name, len(mine) >= need, {"cases": len(mine), "min": need, "failing_now": len(failed)})
        else:
            add(name, len(mine) >= need and not failed,
                {"cases": len(mine), "min": need, "failed": len(failed),
                 "first_failures": [(r["case"], r.get("msg", "")[:300]) for r in failed[:15]]})
    # obligations
    if t.get("obligations"):
        f = ROOT / "Obligations" / (a.task + ".lean")
        rc, out, err = run(["lake", "env", "lean", str(f)], timeout=1800)
        axioms = set()
        for m in re.finditer(r"depends on axioms: \[([^\]]*)\]", out):
            axioms |= {x.strip() for x in m.group(1).split(",") if x.strip()}
        bad_ax = sorted(axioms - ALLOWED_AXIOMS)
        ok = rc == 0 and "error" not in out and not bad_ax and "sorryAx" not in out
        add("obligations", ok, {"axioms": sorted(axioms), "disallowed": bad_ax, "log": (out + err)[-2500:] if not ok else None})
    if a.fast:
        ok = all(c["ok"] for c in checks)
        print(json.dumps({"task": a.task, "ok": ok, "fast": True, "checks": checks}))
        return 0 if ok else 1
    # tests tasks: lint + oracle validation
    if t.get("test_dirs"):
        rc, out, _ = run([sys.executable, "scripts/lint_tests.py", "--min", str(t.get("min_tests", 1))] + t["test_dirs"])
        add("tests_lint", rc == 0, out[-3000:] if rc != 0 else out.strip().splitlines()[-1])
        rc, out, _ = run([sys.executable, "scripts/validate_tests.py"] + t["test_dirs"], timeout=7200)
        add("oracle", rc == 0, out[-3000:] if rc != 0 else out.strip().splitlines()[-1])
    # headers owned by the task must compile standalone with clang (-std=c2x, our include/ only)
    hdrs = [f for f in t.get("owned_files", []) if f.startswith("include/") and f.endswith(".h")]
    if hdrs:
        from c23common import lean_toolchain_dir
        tc = lean_toolchain_dir()
        bad = []
        for h in hdrs:
            if not (ROOT / h).exists():
                bad.append((h, "missing"))
                continue
            src = ROOT / "build" / "hdrcheck.c"
            src.parent.mkdir(parents=True, exist_ok=True)
            src.write_text("#include <%s>\n#include <%s>\nint main(void) { return 0; }\n" % (h[8:], h[8:]))
            rc, out, err = run([str(tc / "bin" / "clang"), "-std=c2x", "-fsyntax-only", "-nostdinc", "-isystem",
                                str(ROOT / "include"), "-ffreestanding", "-Werror=implicit-function-declaration", str(src)])
            if rc != 0:
                bad.append((h, (err or out)[-600:]))
        add("headers_compile", not bad, {"failed": bad} if bad else None)
    # libc via host clang
    if t.get("libc_host"):
        rc, out, _ = run([sys.executable, "scripts/build_libc.py", "--cc", "host"], timeout=3600)
        try:
            bj = json.loads(out[out.index("{"):])
        except Exception:
            bj = {"failures": [{"file": "?", "error": out[-1500:]}]}
        mine = [f for f in bj.get("failures", []) if is_owned(f["file"], owned)]
        others = [f["file"] for f in bj.get("failures", []) if not is_owned(f["file"], owned)]
        add("libc_host_build", not mine, {"own_failures": mine[:10], "other_tasks_failures": others[:20]})
        for req in t["libc_host"]:
            ratio, s = suite_ratio("host", req["suite"])
            add("libc_host:%s" % req["suite"], ratio >= req.get("min_pass", 1.0), {"ratio": round(ratio, 3), "summary": s})
    # e2e with c23cc
    if t.get("e2e") or t.get("ratchet") or t.get("e2e_report") or t.get("ratchet_flags"):
        if (ROOT / "libc" / "src").exists() or (ROOT / "libc" / "arch").exists():
            run([sys.executable, "scripts/build_libc.py", "--cc", "c23cc"], timeout=3600)
    for req in t.get("e2e", []):
        ratio, s = suite_ratio("c23cc", req["suite"], req.get("cflags", ""))
        add(e2e_check_name(req), ratio >= req.get("min_pass", 1.0), {"ratio": round(ratio, 3), "summary": s})
    for req in t.get("e2e_report", []):
        ratio, s = suite_ratio("c23cc", req)
        add("info:e2e:%s" % req, True, {"ratio": round(ratio, 3), "counts": s.get("counts") if isinstance(s, dict) else s})
    # ---- Wave 4: hybrid mode (c23cc compiles the tests, links the clang-built libc in build/hostroot)
    hostlibc_ids = []
    if t.get("ratchet") and (ROOT / "reports" / "ratchet.json").exists():
        hostlibc_ids = json.loads((ROOT / "reports" / "ratchet.json").read_text()).get("c23cc_hostlibc", [])
    if t.get("e2e_fix") or t.get("libc_fix") or hostlibc_ids:
        run([sys.executable, "scripts/build_libc.py", "--cc", "host"], timeout=3600)

    def run_ids(ids, tag):
        out = ROOT / "build" / ("hybrid-%s.json" % tag)
        run_tests_ids(ids, out, ["--cc", "c23cc", "--libc", "host", "--extra-cflags="])
        return {r["id"]: r for r in json.loads(out.read_text())["results"]} if out.exists() else {}

    for req in t.get("e2e_fix", []):
        res = run_ids(req["ids"], "fix-" + req["name"])
        forbid = re.compile(req["forbid"]) if req.get("forbid") else None
        fixed, left = [], []
        for i in req["ids"]:
            r = res.get(i)
            good = r is not None and (r["status"] == "pass" or (
                forbid is not None and r["status"] != "skip" and not forbid.search(r.get("detail") or "")))
            (fixed if good else left).append(i)
        ratio = len(fixed) / max(1, len(req["ids"]))
        add("e2e_fix:%s" % req["name"], ratio >= req.get("min_ok", 1.0),
            {"fixed": len(fixed), "total": len(req["ids"]), "ratio": round(ratio, 3), "need": req.get("min_ok", 1.0),
             "still_failing": left[:40]})
    for req in t.get("libc_fix", []):
        forbid = re.compile(req["forbid"])
        left = []
        for f in req["files"]:
            obj = ROOT / "build" / "libc-fix-check.o"
            rc, out, err = run([str(c23cc_path()), "--sysroot=" + str(ROOT / "build" / "hostroot"), "-c", f,
                                "-o", str(obj), "-O1"], timeout=900)
            if rc != 0 and forbid.search((err or "") + (out or "")):
                left.append(f)
        ratio = 1 - len(left) / max(1, len(req["files"]))
        add("libc_fix:%s" % req["name"], ratio >= req.get("min_ok", 1.0),
            {"total": len(req["files"]), "ratio": round(ratio, 3), "need": req.get("min_ok", 1.0), "still_failing": left[:30]})
    for req in t.get("report", []):
        p = ROOT / req["file"]
        txt = p.read_text(errors="replace") if p.exists() else ""
        missing = [i for i in req["ids"] if i not in txt]
        add("report:%s" % req["file"], p.exists() and len(txt) >= req.get("min_chars", 200) and not missing,
            {"exists": p.exists(), "chars": len(txt), "missing_ids": missing[:40]})
    for req in t.get("lean_proof", []):
        f = ROOT / req["file"]
        txt = f.read_text(errors="replace") if f.exists() else ""
        rc, out, err = run(["lake", "env", "lean", str(f)], timeout=1800) if f.exists() else (1, "", "missing")
        log = (out or "") + (err or "")
        thms = re.findall(r"^\s*(?:private\s+)?theorem\s+([^\s:(\[{]+)", txt, re.M)
        printed = re.findall(r"^\s*#print\s+axioms\s+(\S+)", txt, re.M)
        axioms = set()
        for m in re.finditer(r"depends on axioms: \[([^\]]*)\]", log):
            axioms |= {x.strip() for x in m.group(1).split(",") if x.strip()}
        bad_ax = sorted(axioms - ALLOWED_AXIOMS)
        missing = [i for i in req.get("mention", []) if i not in txt]
        ok = (rc == 0 and "error" not in log and "sorry" not in log and len(thms) >= req.get("min_theorems", 1)
              and len(set(printed) & set(thms)) >= req.get("min_theorems", 1) and not bad_ax and not missing)
        add("lean_proof:%s" % req["file"], ok,
            {"theorems": len(thms), "printed": len(set(printed) & set(thms)), "need": req.get("min_theorems", 1),
             "axioms": sorted(axioms), "disallowed": bad_ax, "missing_mentions": missing,
             "log": log[-2000:] if rc != 0 or "error" in log else None})
    for req in t.get("asm_cov", []):
        import shutil as _sh
        import struct as _st
        d = ROOT / req["dir"]
        (ROOT / "build").mkdir(exist_ok=True)
        files = sorted(d.glob("*.s")) if d.exists() else []
        gas = _sh.which("as")
        objdump = _sh.which("objdump")

        def text_bytes(obj):
            b = obj.read_bytes()
            shoff, = _st.unpack_from("<Q", b, 0x28)
            shentsize, shnum, shstrndx = _st.unpack_from("<HHH", b, 0x3A)
            secs = [_st.unpack_from("<IIQQQQIIQQ", b, shoff + i * shentsize) for i in range(shnum)]
            stro = secs[shstrndx][4]
            for sec in secs:
                nm = b[stro + sec[0]: b.index(b"\0", stro + sec[0])]
                if nm == b".text":
                    return b[sec[4]: sec[4] + sec[5]]
            return b""
        bad, insns, same = [], 0, 0
        for f in files:
            go, co = ROOT / "build" / "asmcov-gas.o", ROOT / "build" / "asmcov-c23.o"
            rc, out, err = run([gas or "as", "--64", "-o", str(go), str(f)], timeout=300)
            if rc != 0:
                bad.append({"file": str(f.relative_to(ROOT)), "gas": (err or out)[-400:]})
                continue
            rc2, dis, _ = run([objdump or "objdump", "-d", str(go)], timeout=300)
            insns += sum(1 for l in dis.splitlines() if re.match(r"^\s+[0-9a-f]+:\t", l))
            rc3, _, _ = run([str(c23cc_path()), "-c", str(f), "-o", str(co)], timeout=300)
            if rc3 == 0 and co.exists() and text_bytes(go) == text_bytes(co):
                same += 1
        rep = d / "REPORT.md"
        ok = (gas is not None and len(files) >= req.get("min_files", 1) and not bad and insns >= req.get("min_insns", 1)
              and rep.exists() and len(rep.read_text(errors="replace")) >= 300)
        add("asm_cov:%s" % req["dir"], ok, {"files": len(files), "gas_rejected": bad[:10], "instructions": insns,
                                           "need_insns": req.get("min_insns", 1), "report": rep.exists(),
                                           "c23cc_text_identical_files": same})
    if hostlibc_ids:
        res = run_ids(hostlibc_ids, "ratchet")
        regress = [i for i in hostlibc_ids if res.get(i, {}).get("status") != "pass"]
        add("ratchet_hostlibc", not regress, {"ratchet_tests": len(hostlibc_ids), "regressions": regress[:50]})
    if t.get("selfcontained"):
        rc, out, _ = run([sys.executable, "scripts/check_selfcontained.py"], timeout=1800)
        add("selfcontained", rc == 0, out[-2000:] if rc != 0 else None)
    if t.get("ratchet"):
        rf = ROOT / "reports" / "ratchet.json"
        ids = json.loads(rf.read_text()).get("c23cc", []) if rf.exists() else []
        if ids:
            out = ROOT / "build" / "ratchet-run.json"
            run_tests_ids(ids, out, ["--extra-cflags="])
            res = json.loads(out.read_text())["results"] if out.exists() else []
            passing = {r["id"] for r in res if r["status"] == "pass"}
            regress = [i for i in ids if i not in passing]
            add("ratchet", not regress, {"ratchet_tests": len(ids), "regressions": regress[:50]})
    # the c23cc ratchet under extra compiler flags (c23cc libc was built above when ratchet_flags is set)
    check_ratchet_flags(t, add)
    check_cmds(t, add)
    check_texinfo(t, add)
    ok = all(c["ok"] for c in checks)
    print(json.dumps({"task": a.task, "ok": ok, "checks": [{"check": c["check"], "ok": c["ok"]} for c in checks]}))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
