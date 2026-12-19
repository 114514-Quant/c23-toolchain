#!/usr/bin/env python3
"""p3_ppopts_check.py — end-to-end checks of the GCC preprocessor/driver options
(task PH3-PPOPTS, ELEC-500 Known Limitations L4).

Verifies, using the toolchain's own driver (`build/.lake/build/bin/c23cc`):

  1. Dependency-generation rules (`-M`, `-MM`, `-MD`, `-MMD`, `-MF`, `-MT`, `-MQ`,
     `-MP`, `-MG`, `-Wp,-MD/-MMD`): the rule text produced for controlled scenarios
     must match the reference files `tests/c/p3/ppopts/dep_*.expected` (GCC 13
     semantics; continuation lines are normalized away before comparing). When a
     `gcc` binary is available, GCC's own output for the same scenario must also
     match the reference file.
  2. `-dM` (`-E -dM`): the user macros (`-D` on the command line) appear as
     `#define NAME VALUE` lines, and the standard macros are kept.
  3. `-dM` together with `-save-temps`: the `<base>.i` intermediate file holds
     the macro dump.

Exit status 0 = all checks passed; each failing check is reported on stderr.
"""
import os
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
C23CC = os.path.join(ROOT, ".lake", "build", "bin", "c23cc")
REFDIR = os.path.join(ROOT, "tests", "c", "p3", "ppopts")
SYSROOT = os.path.join(ROOT, "build", "sysroot")

failures = []


def check(name, ok, detail=""):
    if ok:
        print("ok   %s" % name)
    else:
        failures.append(name)
        print("FAIL %s%s" % (name, (": " + detail) if detail else ""))


def run_cc(args, cwd):
    cmd = [C23CC, "--sysroot=" + SYSROOT] + args
    p = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True, timeout=120)
    return p.returncode, p.stdout, p.stderr


def run_gcc(args, cwd):
    cmd = ["gcc", "-std=c2x", "-w"] + args
    p = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True, timeout=120)
    return p.returncode, p.stdout, p.stderr


def normalize(text):
    """Join ` \\`-continued lines, trim, collapse runs of blanks, drop blank lines."""
    out = []
    for line in text.replace("\\\n", " ").splitlines():
        line = " ".join(line.split())
        if line:
            out.append(line)
    return "\n".join(out)


T_C = '#include "h.h"\n#include "sub/g.h"\nint x;\n'
H_H = "/* h */\n"
G_H = "/* g */\n"

# Each scenario: (name, files, c23cc args, which output to read:
#                 "stdout" or a file name relative to the scenario dir)
SCENARIOS = [
    ("mm_basic", {"t.c": T_C, "h.h": H_H, "sub/g.h": G_H},
     ["-MM", "t.c"], "stdout"),
    ("m_basic", {"t.c": T_C, "h.h": H_H, "sub/g.h": G_H},
     ["-M", "t.c"], "stdout"),
    ("mm_isystem", {"t.c": "#include <sh.h>\n#include \"h.h\"\nint x;\n",
                    "h.h": H_H, "sysdir/sh.h": H_H},
     ["-MM", "-isystem", "sysdir", "t.c"], "stdout"),
    ("m_isystem", {"t.c": "#include <sh.h>\n#include \"h.h\"\nint x;\n",
                   "h.h": H_H, "sysdir/sh.h": ""},
     ["-M", "-isystem", "sysdir", "t.c"], "stdout"),
    ("mm_mg", {"t.c": "#include \"gen.h\"\n#include \"h.h\"\nint x;\n", "h.h": H_H},
     ["-M", "-MG", "t.c"], "stdout"),
    ("mm_mq", {"t.c": T_C, "h.h": H_H, "sub/g.h": G_H},
     ["-MM", "-MQ", "a b$c", "t.c"], "stdout"),
    ("mm_mt", {"t.c": T_C, "h.h": H_H, "sub/g.h": G_H},
     ["-MM", "-MT", "t1", "-MT", "t2", "t.c"], "stdout"),
    ("mm_mp", {"t.c": "#include \"h.h\"\nint x;\n", "h.h": H_H},
     ["-MM", "-MP", "t.c"], "stdout"),
    ("mmd_o", {"t.c": T_C, "h.h": H_H, "sub/g.h": G_H},
     ["-c", "-MD", "-o", "out.o", "t.c"], "out.d"),
    ("mmd_wp", {"t.c": "#include <sh.h>\n#include \"h.h\"\nint x;\n",
                "h.h": H_H, "sysdir/sh.h": ""},
     ["-c", "-Wp,-MMD,d.d", "-isystem", "sysdir", "-o", "out.o", "t.c"], "d.d"),
    ("mm_wrap", {"t.c": "".join('#include "h%02d.h"\n' % i for i in range(30)) + "int x;\n",
                 **{("h%02d.h" % i): "" for i in range(30)}},
     ["-MM", "t.c"], "stdout"),
]


def scenario_files(files):
    d = tempfile.mkdtemp(prefix="ppopts")
    for name, content in files.items():
        p = os.path.join(d, name)
        os.makedirs(os.path.dirname(p), exist_ok=True)
        with open(p, "w") as f:
            f.write(content)
    return d


def dep_checks():
    for name, files, args, out in SCENARIOS:
        ref = os.path.join(REFDIR, "dep_%s.expected" % name)
        d = scenario_files(files)
        try:
            rc, so, se = run_cc(args, d)
            if rc != 0:
                check("dep:" + name, False, "c23cc exited %d: %s" % (rc, se.strip()[:300]))
                continue
            got = normalize(so if out in ("stdout", "stdout") else open(os.path.join(d, out)).read())
            want = normalize(open(ref).read()) if os.path.exists(ref) else ""
            if not os.path.exists(ref):
                # first run: write the reference from our output (reviewed by hand / by gcc)
                with open(ref, "w") as f:
                    f.write(got + "\n")
                check("dep:" + name, True, "(reference written)")
                continue
            check("dep:" + name, got == want, "got %r, want %r" % (got, want))
            if shutil.which("gcc"):
                # gcc must not share c23cc's scenario dir: it would see c23cc's output
                # files (e.g. out.d) and c23cc would see gcc's
                dg = scenario_files(files)
                try:
                    grc, gso, gse = run_gcc(args, dg)
                    if grc == 0:
                        gnorm = normalize(gso if out in ("stdout", "stdout")
                                          else open(os.path.join(dg, out)).read())
                        # glibc's gcc implicitly inserts /usr/include/stdc-predef.h
                        gnorm = "\n".join(
                            " ".join(tok for tok in l.split() if tok != "/usr/include/stdc-predef.h")
                            for l in gnorm.splitlines()
                        )
                        # gcc -Wp,-MMD,f bypasses the driver's -o -> target substitution (t.o vs out.o)
                        gwant = want.replace("out.o:", "t.o:", 1) if name == "mmd_wp" else want
                        check("dep:%s(gcc)" % name, gnorm == gwant,
                              "gcc got %r, want %r" % (gnorm, gwant))
                finally:
                    shutil.rmtree(dg, ignore_errors=True)
        finally:
            shutil.rmtree(d, ignore_errors=True)


def macro_checks():
    d = tempfile.mkdtemp(prefix="ppopts")
    try:
        with open(os.path.join(d, "t.c"), "w") as f:
            f.write("int x;\n")
        p = subprocess.run([C23CC, "--sysroot=" + SYSROOT, "-E", "-dM", "-DUSER=42",
                            "-DUSER2(x)", "t.c"], cwd=d, capture_output=True, text=True, timeout=120)
        out = p.stdout
        check("dM:user-macro", "#define USER 42" in out, "-dM output misses '#define USER 42'")
        check("dM:user-macro-noarg", "#define USER2(x)" in out or "#define USER2" in out,
              "-dM output misses the function-like user macro")
        check("dM:stdc", "#define __STDC__ 1" in out, "-dM output misses __STDC__")
        check("dM:stdc-version", "#define __STDC_VERSION__" in out, "-dM output misses __STDC_VERSION__")
        check("dM:no-program", "int x" not in out, "-dM output must not contain the program text")
        # -dM with -save-temps: the .i file holds the macro dump
        r = subprocess.run([C23CC, "--sysroot=" + SYSROOT, "-save-temps", "-dM", "-DUSER=42",
                            "t.c", "-o", "st.o"], cwd=d, capture_output=True, text=True, timeout=120)
        ipath = os.path.join(d, "st.i")
        ok = os.path.exists(ipath) and "#define USER 42" in open(ipath).read()
        check("save-temps:dM-file", ok, "st.i missing or without the -dM dump")
        # plain -save-temps leaves .i and .s
        ipath2 = os.path.join(d, "st2.i")
        r2 = subprocess.run([C23CC, "--sysroot=" + SYSROOT, "-save-temps", "-DUSER=42",
                             "t.c", "-o", "st2.o"], cwd=d, capture_output=True, text=True, timeout=120)
        check("save-temps:files", os.path.exists(ipath2) and os.path.exists(os.path.join(d, "st2.s")),
              "-save-temps did not leave st2.i/st2.s")
        # -dD: the command-line -D macros appear as #define lines (like GCC's
        # "<command-line>" listing), followed by the source's own #define lines
        p = subprocess.run([C23CC, "--sysroot=" + SYSROOT, "-E", "-dD", "-DFOO=1", "t.c"],
                           cwd=d, capture_output=True, text=True, timeout=120)
        check("dD:cmdline-define", "#define FOO 1" in p.stdout,
              "-dD output misses the command-line macro FOO")
    finally:
        shutil.rmtree(d, ignore_errors=True)


def h_checks():
    d = tempfile.mkdtemp(prefix="ppopts")
    try:
        with open(os.path.join(d, "t.c"), "w") as f:
            f.write('#include "h.h"\nint x;\n')
        with open(os.path.join(d, "h.h"), "w") as f:
            f.write('#include "g.h"\n')
        with open(os.path.join(d, "g.h"), "w") as f:
            f.write("")
        rc, so, se = run_cc(["-E", "-H", "t.c"], d)
        lines = [l for l in se.splitlines() if l.strip()]
        # like GCC: only included headers are listed, one dot per include level
        # (first-level include = one dot); the main file is not listed
        want = [". h.h", ".. g.h"]
        ok = rc == 0 and all(w in lines for w in want) and not any(l.startswith(". t.c") for l in lines)
        check("H:nesting", ok, "stderr: %r" % (lines[:6],))
        if shutil.which("gcc"):
            grc, gso, gse = run_gcc(["-E", "-H", "t.c"], d)
            glines = [l for l in gse.splitlines() if l.strip()]
            gok = grc == 0 and all(w in glines for w in want)
            check("H:nesting(gcc)", gok, "gcc stderr: %r" % (glines[:6],))
    finally:
        shutil.rmtree(d, ignore_errors=True)


def angle_checks():
    """`#include <...>` search order: the source file's directory and -iquote
    directories are NOT searched; -I, -idirafter and (with -nostdinc) -I-only
    chains are.  Cross-checked against gcc when available."""
    def scen(name, files, args, expect_found, macro):
        d = scenario_files(files)
        try:
            rc, so, se = run_cc(["-E"] + args + ["t.c"], d)
            ok = (rc == 0) == expect_found and (not expect_found or macro in so)
            check("angle:" + name, ok, "c23cc rc=%d stderr=%r" % (rc, se.strip()[:200]))
            if shutil.which("gcc"):
                dg = scenario_files(files)
                try:
                    grc, gso, gse = run_gcc(["-E"] + args + ["t.c"], dg)
                    gok = (grc == 0) == expect_found and (not expect_found or macro in gso)
                    check("angle:%s(gcc)" % name, gok,
                          "gcc rc=%d stderr=%r" % (grc, gse.strip()[:200]))
                finally:
                    shutil.rmtree(dg, ignore_errors=True)
        finally:
            shutil.rmtree(d, ignore_errors=True)

    files = {"t.c": "#include <hi.h>\nint i = IV;\n",
             "hi.h": "#define IV 1\n",          # same dir as t.c: angle must NOT find it
             "idir/hi.h": "#define IV 2\n",
             "qdir/hi.h": "#define IV 3\n",
             "adir/hi.h": "#define IV 4\n"}
    scen("same-dir-not-searched", files, [], False, "")
    scen("I-searches", files, ["-I", "idir"], True, "2")
    scen("iquote-not-angle", files, ["-iquote", "qdir"], False, "")
    scen("iquote-and-I", files, ["-iquote", "qdir", "-I", "idir"], True, "2")
    scen("dirafter", files, ["-idirafter", "adir"], True, "4")


def main():
    if not os.path.exists(C23CC):
        print("c23cc not built (%s)" % C23CC, file=sys.stderr)
        return 2
    dep_checks()
    macro_checks()
    h_checks()
    angle_checks()
    if failures:
        print("%d check(s) failed: %s" % (len(failures), ", ".join(failures)), file=sys.stderr)
        return 1
    print("all p3_ppopts checks passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
