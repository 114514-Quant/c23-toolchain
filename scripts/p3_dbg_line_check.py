#!/usr/bin/env python3
"""p3_dbg_line_check.py — verify -g line tables name the real source file
(task L3-DBG3-LINE).

For every C program in tests/dbg_line/ the script:
  1. compiles it with `c23cc -g -O0`, runs it and compares stdout with the
     expected output in the file's `/* EXPECT: ... */` comment,
  2. checks the .debug_line file-name table (readelf --debug-dump=rawline):
     one entry per source file, the main file present,
  3. checks the decoded line table (readelf --debug-dump=decodedline): every
     row is attributed to the file the code really came from (main file vs
     included header), and `#line` renumbering/renaming matches gcc,
  4. checks DW_AT_decl_file of subprogram and variable DIEs against the file
     table (the DIE must name the real defining file),
  5. checks that code inlined at -O2 is attributed to the inlined function's
     own file/line (no DW_TAG_inlined_subroutine required),
  6. checks the negative case: compiling WITHOUT -g emits no .debug_line,
  7. when a reference toolchain (gcc + gdb) is installed, cross-checks with
     gdb that a breakpoint on a header line resolves identically in our
     binary and a gcc -g reference build (skipped, with a note, otherwise).

Exit status 0 = all checks passed; 1 = at least one failure (details on
stdout).
"""

import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CC = ROOT / ".lake" / "build" / "bin" / "c23cc"
TESTS = ROOT / "tests" / "dbg_line"
WORK = ROOT / "build" / "p3-dbg-line"

failures = []
notes = []

# per-test header expectations: header file name and the header line that
# must appear in the line table (the body line of the header's function)
HDR_NAME = {"t02-header.c": "t02-hdr.h", "t04-inline.c": "t04-inline.h"}
HDR_LINE = {"t02-header.c": 3, "t04-inline.c": 4}
# per-test subprogram -> file suffix its DW_AT_decl_file must end with
SUBPROG_FILE = {
    "t01-single.c": [("twice", "t01-single.c"), ("main", "t01-single.c")],
    "t02-header.c": [("hcount", "t02-hdr.h")],
    "t03-line.c": [("mk", "gen.c"), ("five", "gen.c"), ("main", "gen.c")],
}
# per-test variable -> file suffix its DW_AT_decl_file must end with
VAR_FILE = {"t02-header.c": [("hits", "t02-hdr.h")]}
# gdb cross-checks: test -> breakpoints on real source lines (header lines
# included); each must resolve identically in our binary and a gcc -g build
GDB_PROBES = {
    "t02-header.c": ["t02-hdr.h:2", "t02-header.c:4"],
    "t04-inline.c": ["t04-inline.h:2"],
}


def check(tid, ok, what):
    if not ok:
        failures.append({"test": tid, "problem": what})


def run(cmd):
    return subprocess.run([str(c) for c in cmd], capture_output=True, text=True)


def expect_value(src):
    m = re.search(r"/\*\s*EXPECT:\s*(.*?)\s*\*/", src, re.S)
    return m.group(1) if m else None


def file_table(rawline_out):
    """File-name table from `readelf --debug-dump=rawline`: {entry: name}."""
    tbl = {}
    in_tbl = False
    for line in rawline_out.splitlines():
        if "File Name Table" in line:
            in_tbl = True
            continue
        if in_tbl:
            m = re.match(r"\s*(\d+)\s+\d+\s+\d+\s+\d+\s+(\S+)\s*$", line)
            if m:
                tbl[int(m.group(1))] = m.group(2)
            elif "Entry" in line or line.strip() == "":
                continue
            else:
                in_tbl = False
    return tbl


def decoded_rows(decoded_out):
    """Rows from `readelf --debug-dump=decodedline`: [(file, line), ...]
    (end_sequence rows with line `-` are skipped)."""
    rows = []
    for line in decoded_out.splitlines():
        m = re.match(r"\s*(\S+)\s+(-?\d+)\s+0x[0-9a-f]+", line)
        if m and m.group(2) != "-":
            rows.append((m.group(1), int(m.group(2))))
    return rows


def die_blocks(info_out):
    """Split `readelf --debug-dump=info` output into (level, tag, attrs)."""
    dies = []
    cur = None
    for line in info_out.splitlines():
        m = re.match(r"\s*<(\d+)><[0-9a-f]+>: Abbrev Number: \d+ \((DW_TAG_\w+)\)",
                     line)
        if m:
            cur = {"level": int(m.group(1)), "tag": m.group(2), "attrs": {}}
            dies.append(cur)
            continue
        m = re.match(r"\s*<[0-9a-f]+>\s+DW_AT_(\w+)\s*:\s*(.*)", line)
        if m and cur is not None:
            cur["attrs"][m.group(1)] = m.group(2).strip()
    return dies


def attr_name(v):
    """DW_AT_name value: '(indirect string, offset: 0x..): bits' -> 'bits'."""
    m = re.search(r":\s*([^:]+)$", v)
    return m.group(1).strip() if m else v.strip()


def decl_file_map(dies, tbl, tag):
    """{source name: file-table name of the DIE's DW_AT_decl_file}."""
    out = {}
    for d in dies:
        if d["tag"] != tag:
            continue
        nm = attr_name(d["attrs"].get("name", ""))
        m = re.search(r"(\d+)\s*$", d["attrs"].get("decl_file", ""))
        if nm and m:
            out[nm] = tbl.get(int(m.group(1)), "?%s" % m.group(1))
    return out


def gdb_break(b, binary):
    argv = ["gdb", "-batch", "-ex", "break %s" % b, "-ex", "run",
            "-ex", "info line %s" % b, "-ex", "continue", str(binary)]
    r = subprocess.run(argv, capture_output=True, text=True)
    return r.stdout + r.stderr


def norm_gdb(out):
    keep = []
    for line in out.splitlines():
        line = line.strip()
        if not line or line.startswith(("Breakpoint", "Reading", "Loaded",
                                        "[Thread", "Run till", "warning:",
                                        "GNU", "License", "This is free",
                                        'Type "', "For bug", "Find the GDB",
                                        "Using host libthread_db",
                                        "[Inferior")):
            continue
        line = re.sub(r"0x[0-9a-f]+", "ADDR", line)
        line = re.sub(r"\s+", " ", line)
        keep.append(line)
    return keep


def main():
    WORK.mkdir(parents=True, exist_ok=True)
    files = sorted(TESTS.glob("*.c"))
    if not files:
        print("no test files in %s" % TESTS)
        return 1
    have_gdb = shutil.which("gdb") is not None
    have_gcc = shutil.which("gcc") is not None
    if not (have_gdb and have_gcc):
        notes.append("gdb/gcc not installed: the header-line breakpoint "
                     "cross-check against a gcc -g reference is skipped "
                     "(the readelf line-table checks below are the active "
                     "gate)")

    for src in files:
        tid = src.name
        text = src.read_text()
        want = expect_value(text)
        exe = WORK / src.stem
        r = run([CC, "-g", "-O0", src, "-o", exe])
        check(tid, r.returncode == 0,
              "c23cc -g -O0 failed: %s" % (r.stderr.strip()[-300:]
                                           or r.stdout.strip()[-300:]))
        if r.returncode != 0:
            continue

        # 1. run it and compare stdout with the EXPECT comment
        rr = run([exe])
        check(tid, rr.returncode == 0, "program exited with %d" % rr.returncode)
        if want is not None:
            got = " ".join(rr.stdout.split())
            check(tid, got == want, "output %r != expected %r" % (got, want))

        # 2. line table: file-name table + decoded rows
        tbl = file_table(run(["readelf", "--debug-dump=rawline", exe]).stdout)
        rows = decoded_rows(run(["readelf", "--debug-dump=decodedline",
                                 exe]).stdout)
        names = set(tbl.values())
        check(tid, any(n.endswith(tid) for n in names),
              "file table lacks the main file %r (got %r)" % (tid, names))

        dies = die_blocks(run(["readelf", "--debug-dump=info", exe]).stdout)
        sf = decl_file_map(dies, tbl, "DW_TAG_subprogram")
        vf = decl_file_map(dies, tbl, "DW_TAG_variable")

        for fn, suffix in SUBPROG_FILE.get(tid, []):
            check(tid, sf.get(fn, "").endswith(suffix),
                  "decl_file of `%s` = %r, want a file ending in %r"
                  % (fn, sf.get(fn), suffix))
        for vn, suffix in VAR_FILE.get(tid, []):
            check(tid, vf.get(vn, "").endswith(suffix),
                  "decl_file of variable `%s` = %r, want a file ending in %r"
                  % (vn, vf.get(vn), suffix))

        if tid == "t01-single.c":
            # exactly one file entry; every row belongs to the main file
            check(tid, len(names) == 1,
                  "single-file program must have exactly one file-table "
                  "entry, got %r" % names)
            bad = [f for f, _ in rows if not f.endswith(tid)]
            check(tid, not bad,
                  "rows not attributed to the main file: %r" % bad[:5])
        elif tid in HDR_NAME:
            hname = HDR_NAME[tid]
            check(tid, any(n.endswith(hname) for n in names),
                  "file table lacks the header %r (got %r)" % (hname, names))
            hrows = sorted(ln for f, ln in rows if f.endswith(hname))
            check(tid, HDR_LINE[tid] in hrows,
                  "no line-table row for %s:%d (header rows: %r)"
                  % (hname, HDR_LINE[tid], sorted(set(hrows))))
            mrows = [(f, ln) for f, ln in rows if f.endswith(tid)]
            check(tid, mrows != [],
                  "no line-table rows attributed to the main file")

        if tid == "t03-line.c":
            # `#line 100 "gen.c"` / `#line 5`: renamed file + renumbered lines
            grows = sorted(ln for f, ln in rows if f.endswith("gen.c"))
            for want in (5, 7, 100):
                check(tid, want in grows,
                      "gen.c rows %r lack renumbered line %d" % (grows, want))
            check(tid, not [f for f, _ in rows if f.endswith(tid)],
                  "#line-renamed code must not be attributed to the real "
                  "main file")
            cu = re.search(r"DW_AT_name\s*:\s*(?:\(indirect string[^)]*\):\s*)?"
                           r"(\S*gen\.c)", run(["readelf", "--debug-dump=info",
                                                exe]).stdout)
            check(tid, cu is None,
                  "CU DW_AT_name must stay the real main file, not the "
                  "#line-renamed one")

    # negative: without -g there is no .debug_line at all
    plain = WORK / "t02-nog"
    r = run([CC, "-O0", TESTS / "t02-header.c", "-o", plain])
    if r.returncode == 0:
        secs = run(["readelf", "-S", plain]).stdout
        check("no-debug-flag", ".debug_line" not in secs,
              "build without -g must not emit .debug_line")
    else:
        check("no-debug-flag", False, "plain -O0 build failed")

    # -O2: inlined code is attributed to the inlined function's file
    o2 = WORK / "t04-inline-O2"
    r = run([CC, "-g", "-O2", TESTS / "t04-inline.c", "-o", o2])
    check("t04-inline-O2", r.returncode == 0,
          "-O2 build failed: %s" % r.stderr.strip()[-200:])
    if r.returncode == 0:
        rows = decoded_rows(run(["readelf", "--debug-dump=decodedline",
                                 o2]).stdout)
        hrows = sorted(ln for f, ln in rows if f.endswith("t04-inline.h"))
        check("t04-inline-O2", HDR_LINE["t04-inline.c"] in hrows,
              "inlined header code not attributed to t04-inline.h at -O2 "
              "(header rows: %r)" % sorted(set(hrows)))
        check("t04-inline-O2", [ln for f, ln in rows if f.endswith("t04-inline.c")] != [],
              "-O2 line table lost the main-file rows")

    # gdb cross-check: a breakpoint on a header line resolves in both
    if have_gdb and have_gcc:
        for tid, brk in GDB_PROBES.items():
            src = TESTS / tid
            exe = WORK / src.stem
            ref = WORK / (src.stem + "-ref")
            rg = run(["gcc", "-g", "-O0", str(src), "-o", ref])
            if rg.returncode != 0:
                check("gdb:" + tid, False,
                      "gcc reference build failed: %s"
                      % rg.stderr.strip()[-200:])
                continue
            for b in brk:
                ours = norm_gdb(gdb_break(b, exe))
                theirs = norm_gdb(gdb_break(b, ref))
                check("gdb:" + tid, ours != [],
                      "gdb produced no parseable output for %r" % b)
                check("gdb:" + tid, ours == theirs,
                      "gdb answers differ from gcc for %r:\n  ours: %s\n"
                      "  gcc: %s" % (b, ours, theirs))

    for n in notes:
        print("note: %s" % n)
    if failures:
        for x in failures:
            print("FAIL %s: %s" % (x["test"], x["problem"]))
        print("%d failure(s) over %d files" % (len(failures), len(files)))
        return 1
    print("dbg-line: %d files, all checks passed" % len(files))
    return 0


if __name__ == "__main__":
    sys.exit(main())
