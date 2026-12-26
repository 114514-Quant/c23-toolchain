#!/usr/bin/env python3
"""Build the C library into a sysroot. LOCKED (Leader-owned).

  build_libc.py --cc c23cc   → build/sysroot  (the real, self-contained toolchain build)
  build_libc.py --cc host    → build/hostroot (reference build with Lean's bundled clang; only for
                                developing/testing libc before c23cc can compile it)

Layout produced: <root>/include (copy of include/), <root>/lib/crt1.o, <root>/lib/libc.a, and empty archives
<root>/lib/lib{m,pthread,rt,dl,util,resolv,crypt,xnet}.a (everything they provide elsewhere is in libc.a; the
empty archives let `-lm -lpthread` build lines link, as with musl).
Sources: libc/src/**/*.c, libc/arch/x86_64/*.s (crt1.s becomes crt1.o, rcrt1.s becomes rcrt1.o, the rest go
into libc.a).

Static PIE runtime (ELEC-500 MAN108, --cc c23cc only): a second pass compiles the same C sources with -fPIE
and assembles the same .s files (except crt1.s and rcrt1.s) into <root>/lib/pie/libc.a, the C library that
`c23cc -pie` links together with <root>/lib/rcrt1.o (the static-PIE start file, built from
libc/arch/x86_64/rcrt1.s when that file exists). --pie auto (the default) runs the pass only when the
compiler accepts -fPIE without the "not supported" warning; --pie on forces it, --pie off skips it. The
summary reports the pass under "pie"; a failing file in an enabled pass fails the build like any other.

Prints a JSON summary; exit 1 if any source failed (all files are attempted).
"""
from __future__ import annotations

import argparse
import json
import shutil
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from c23common import ROOT, c23cc_path, lean_toolchain_dir, run  # noqa: E402


# Libraries that glibc splits out of libc; here their contents are part of libc.a (FIX-P2-MAN41).
EMPTY_LIBS = ("m", "pthread", "rt", "dl", "util", "resolv", "crypt", "xnet")


def pie_supported(objdir: Path) -> tuple[bool, str]:
    """True when c23cc accepts -fPIE (no "not supported" warning, exit 0)."""
    probe = objdir / "pie_probe.c"
    probe.write_text("int pie_probe_v = 1;\nint *pie_probe_p = &pie_probe_v;\n")
    rc, so, se = run([str(c23cc_path()), "-fPIE", "-c", str(probe), "-o", str(objdir / "pie_probe.o")], timeout=120)
    text = (se or "") + (so or "")
    if rc != 0:
        return False, "c23cc -fPIE -c failed: " + text[-300:]
    if "not supported" in text:
        return False, "c23cc ignores -fPIE"
    return True, "c23cc accepts -fPIE"


def build_pie(a, out: Path, srcs: list, asms: list, failures: list) -> dict:
    """Second pass: the -fPIE C library for static PIE executables, <out>/lib/pie/libc.a."""
    objdir = ROOT / "build" / "obj-c23cc-pie"
    shutil.rmtree(objdir, ignore_errors=True)
    objdir.mkdir(parents=True)
    if a.pie == "off":
        return {"enabled": False, "reason": "--pie off"}
    ok, reason = pie_supported(objdir)
    if a.pie == "auto" and not ok:
        return {"enabled": False, "reason": reason}
    (out / "lib" / "pie").mkdir(parents=True, exist_ok=True)
    objs, nfail = [], 0
    for src in srcs + [s for s in asms if s.name not in ("crt1.s", "rcrt1.s")]:
        rel = src.relative_to(ROOT)
        obj = objdir / (str(rel).replace("/", "__") + ".o")
        cmd = [str(c23cc_path()), "--sysroot=" + str(out), "-fPIE", "-c", str(src), "-o", str(obj), "-O1"]
        rc, so, se = run(cmd, timeout=300)
        if rc != 0:
            nfail += 1
            failures.append({"file": "pie:" + str(rel), "error": (se or so)[-1500:]})
            if a.v:
                print("FAIL (pie) %s\n%s" % (rel, (se or so)[-1500:]))
            continue
        objs.append(obj)
    archive = out / "lib" / "pie" / "libc.a"
    if objs:
        rc, so, se = run([str(ROOT / ".lake" / "build" / "bin" / "c23ar"), "rcs", str(archive)] + [str(o) for o in objs],
                         timeout=300)
        if rc != 0:
            nfail += 1
            failures.append({"file": "pie:libc.a", "error": (se or so)[-1500:]})
    return {"enabled": True, "reason": reason, "compiled": len(objs), "failed": nfail,
            "archive": archive.exists(), "rcrt1": (out / "lib" / "rcrt1.o").exists()}


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--cc", choices=["c23cc", "host"], default="c23cc")
    ap.add_argument("--pie", choices=["auto", "on", "off"], default="auto",
                    help="build the static-PIE runtime lib/pie/libc.a (c23cc only; auto = if -fPIE is supported)")
    ap.add_argument("-v", action="store_true")
    a = ap.parse_args()
    out = ROOT / "build" / ("sysroot" if a.cc == "c23cc" else "hostroot")
    objdir = ROOT / "build" / ("obj-" + a.cc)
    shutil.rmtree(out, ignore_errors=True)
    shutil.rmtree(objdir, ignore_errors=True)
    (out / "lib").mkdir(parents=True)
    objdir.mkdir(parents=True)
    if (ROOT / "include").exists():
        shutil.copytree(ROOT / "include", out / "include")
    else:
        (out / "include").mkdir()
    tc = lean_toolchain_dir()
    if a.cc == "host" and tc is None:
        print("build_libc: Lean toolchain (clang) not found", file=sys.stderr)
        return 2
    srcs = sorted((ROOT / "libc" / "src").rglob("*.c")) if (ROOT / "libc" / "src").exists() else []
    asms = sorted((ROOT / "libc" / "arch" / "x86_64").glob("*.s")) if (ROOT / "libc" / "arch" / "x86_64").exists() else []
    failures = []
    objs = []
    crt1 = None
    rcrt1 = None
    for src in srcs + asms:
        rel = src.relative_to(ROOT)
        obj = objdir / (str(rel).replace("/", "__") + ".o")
        if a.cc == "c23cc":
            cmd = [str(c23cc_path()), "--sysroot=" + str(out), "-c", str(src), "-o", str(obj), "-O1"]
        else:
            cmd = [str(tc / "bin" / "clang"), "-std=c2x", "-nostdinc", "-isystem", str(out / "include"),
                   "-ffreestanding", "-fno-builtin", "-fno-stack-protector", "-fno-pic", "-O1", "-w",
                   "-c", str(src), "-o", str(obj)]
        rc, so, se = run(cmd, timeout=300)
        if rc != 0:
            failures.append({"file": str(rel), "error": (se or so)[-1500:]})
            if a.v:
                print("FAIL %s\n%s" % (rel, (se or so)[-1500:]))
            continue
        if src.name == "crt1.s":
            crt1 = obj
        elif src.name == "rcrt1.s":
            rcrt1 = obj
        else:
            objs.append(obj)
    if crt1 is not None:
        shutil.copy(crt1, out / "lib" / "crt1.o")
    if rcrt1 is not None:
        shutil.copy(rcrt1, out / "lib" / "rcrt1.o")
    archive = out / "lib" / "libc.a"
    if objs:
        if a.cc == "c23cc":
            cmd = [str(ROOT / ".lake" / "build" / "bin" / "c23ar"), "rcs", str(archive)] + [str(o) for o in objs]
        else:
            cmd = [str(tc / "bin" / "llvm-ar"), "rcs", str(archive)] + [str(o) for o in objs]
        rc, so, se = run(cmd, timeout=300)
        if rc != 0:
            failures.append({"file": "libc.a", "error": (se or so)[-1500:]})
    for name in EMPTY_LIBS:
        (out / "lib" / ("lib%s.a" % name)).write_bytes(b"!<arch>\n")
    pie = build_pie(a, out, srcs, asms, failures) if a.cc == "c23cc" else {"enabled": False, "reason": "--cc host"}
    summary = {"cc": a.cc, "sources": len(srcs) + len(asms),
               "compiled": len(objs) + (1 if crt1 else 0) + (1 if rcrt1 else 0),
               "failed": len(failures), "crt1": crt1 is not None, "rcrt1": rcrt1 is not None,
               "archive": archive.exists(), "pie": pie, "failures": failures[:50]}
    print(json.dumps(summary, indent=1))
    return 0 if not failures else 1


if __name__ == "__main__":
    sys.exit(main())
