#!/usr/bin/env python3
"""check_dwarf.py — verify the DWARF debug information emitted by `c23cc -g` (task PH2-DWARF-LINE).

For every program in tests/c/p2/debug/ (helper units under aux/ are skipped) the script:
  1. compiles it to an object file with `-g` (and to assembly to learn the expected
     statement rows from the `.loc` directives),
  2. checks with `readelf -S` that all six debug sections are present,
  3. checks the `.debug_info` dump: one compile unit with producer / language / name /
     comp_dir / low_pc / high_pc / stmt_list, and one DW_TAG_subprogram per function
     symbol of the object,
  4. checks the decoded line table (`readelf --debug-dump=decodedline`, cross-checked
     with `objdump --dwarf=decodedline`): every statement line of the assembly appears,
     addresses are monotonically non-decreasing inside each sequence, and every sequence
     ends with an end_sequence entry at or after its last row,
  5. if `gdb` is installed, additionally verifies breakpoints, `bt`, `stepi` unwinding
     and `finish` on a linked executable (skipped when gdb or the libc sysroot is
     absent), and a two-object link keeps each compile unit's own name, stmt_list
     and string offsets.

Exit status 0 = all checks passed; 1 = at least one failure (details on stdout as JSON).
"""

import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CC = ROOT / ".lake" / "build" / "bin" / "c23cc"
TESTS = ROOT / "tests" / "c" / "p2" / "debug"
WORK = ROOT / "build" / "check-dwarf"
# the sysroot (built by scripts/build_libc.py) supplies the system headers; without one
# fall back to the repository's own include/ directory
INC_FLAGS = ([] if (ROOT / "build" / "sysroot" / "include").exists()
             else (["-isystem", str(ROOT / "include")] if (ROOT / "include").exists() else []))

failures: list = []


def fail(tid: str, what: str) -> None:
    failures.append({"test": tid, "problem": what})


def run(cmd: list) -> str:
    p = subprocess.run(cmd, capture_output=True, text=True)
    if p.returncode != 0:
        raise RuntimeError("%s exited %d: %s" % (" ".join(cmd), p.returncode, p.stderr[-500:]))
    return p.stdout


def loc_lines(asm: str) -> set:
    """Statement line numbers, from the `.loc file line col` directives of the assembly."""
    out = set()
    for m in re.finditer(r"^\s*\.loc\s+\d+\s+(\d+)(?:\s+\d+)?\s*$", asm, re.M):
        out.add(int(m.group(1)))
    return out


def decoded_rows(dump: str) -> list:
    """Rows of `readelf --debug-dump=decodedline`: [(line_or_None, addr)], None = end_sequence."""
    rows = []
    for line in dump.splitlines():
        m = re.match(r"\s*(\S+)\s+(\d+|-)\s+((?:0x)?[0-9a-fA-F]+)", line)
        if m:
            rows.append((None if m.group(2) == "-" else int(m.group(2)), int(m.group(3), 16)))
    return rows


def func_symbols(obj: Path) -> set:
    """Names of all FUNC symbols of an object file."""
    out = set()
    for line in run(["readelf", "-s", str(obj)]).splitlines():
        cols = line.split()
        if len(cols) >= 8 and cols[3] == "FUNC":
            out.add(cols[7].split("@")[0])
    return out


def check_info(tid: str, obj: Path, src: Path) -> None:
    dump = run(["readelf", "--debug-dump=info", str(obj)])
    cus = dump.count("DW_TAG_compile_unit")
    if cus != 1:
        fail(tid, "expected exactly 1 DW_TAG_compile_unit, found %d" % cus)
        return
    for attr in ("DW_AT_producer", "DW_AT_language", "DW_AT_name", "DW_AT_comp_dir",
                 "DW_AT_low_pc", "DW_AT_high_pc", "DW_AT_stmt_list"):
        if attr not in dump:
            fail(tid, "compile unit is missing %s" % attr)
    names = set(re.findall(r"DW_AT_name\s*:.*?(?:indirect string, offset: \S+):\s*(\S+)", dump))
    plain = set(re.findall(r"DW_AT_name\s*:\s*(\S+)", dump))
    names |= plain
    funcs = func_symbols(obj)
    for f in sorted(funcs):
        if f not in names:
            fail(tid, "no DW_TAG_subprogram for function %s" % f)
    if dump.count("DW_TAG_subprogram") < len(funcs):
        fail(tid, "fewer DW_TAG_subprogram entries than function symbols")
    if "DW_AT_external" not in dump:
        fail(tid, "subprograms carry no DW_AT_external")
    if "DW_AT_decl_file" not in dump or "DW_AT_decl_line" not in dump:
        fail(tid, "subprograms carry no decl_file/decl_line")


def check_line(tid: str, obj: Path, asm: str) -> None:
    dump = run(["readelf", "--debug-dump=decodedline", str(obj)])
    rows = decoded_rows(dump)
    if not rows:
        fail(tid, "decoded line table is empty")
        return
    # objdump must decode the same section without error
    od = subprocess.run(["objdump", "--dwarf=decodedline", str(obj)],
                        capture_output=True, text=True)
    if od.returncode != 0 or not od.stdout.strip():
        fail(tid, "objdump --dwarf=decodedline failed or produced no output")
    # every statement line of the assembly must appear in the table
    have = {ln for ln, _ in rows if ln is not None}
    want = loc_lines(asm)
    missing = sorted(want - have)
    if missing:
        fail(tid, "statement lines missing from the line table: %s" % missing)
    # per sequence: addresses non-decreasing, end_sequence at or after the last row
    seq, seqs = [], []
    for ln, addr in rows:
        if ln is None:
            if addr < max(a for _, a in seq) if seq else False:
                fail(tid, "end_sequence address below the last row of a sequence")
            seqs.append(len(seq))
            seq = []
        else:
            seq.append((ln, addr))
    if not seqs:
        fail(tid, "no end_sequence entry in the line table")
    cur = []
    for ln, addr in rows:
        if ln is None:
            cur = []
            continue
        if cur and addr < cur[-1][1]:
            fail(tid, "line table addresses not monotonic (0x%x after 0x%x)" % (addr, cur[-1][1]))
            break
        cur.append((ln, addr))


def func_symbols_with_size(obj: Path) -> list:
    """(name, value, size) of all FUNC symbols of an object file."""
    out = []
    for line in run(["readelf", "-s", str(obj)]).splitlines():
        cols = line.split()
        if len(cols) >= 8 and cols[3] == "FUNC":
            out.append((cols[7].split("@")[0], int(cols[1], 16), int(cols[2])))
    return out


def run_readelf(obj: Path, flag: str) -> str:
    return run(["readelf", flag, str(obj)])


def frame_syms(obj: Path) -> list:
    """(name, value, size) of all FUNC symbols of an object file."""
    out = []
    for line in run_readelf(obj, "-s").splitlines():
        cols = line.split()
        if len(cols) >= 8 and cols[3] == "FUNC":
            out.append((cols[7].split("@")[0], int(cols[1], 16), int(cols[2])))
    return out


def fde_blocks(dump: str) -> list:
    """Split `readelf --debug-dump=frames` output into per-FDE blocks.

    Returns [(pc_start, pc_end, [(op, args)])]."""
    blocks, cur, pc = [], None, None
    for line in dump.splitlines():
        m = re.search(r"FDE cie=\S+ pc=([0-9a-fA-F]+)\.\.([0-9a-fA-F]+)", line)
        if m:
            if cur is not None and pc:
                blocks.append((pc[0], pc[1], cur))
            pc = (int(m.group(1), 16), int(m.group(2), 16))
            cur = []
        elif cur is not None:
            m2 = re.match(r"\s+DW_CFA_([a-z_0-9]+):?\s*(.*)", line)
            if m2:
                cur.append((m2.group(1), m2.group(2).strip()))
    if cur is not None and pc:
        blocks.append((pc[0], pc[1], cur))
    return blocks


def check_frames(tid: str, obj: Path) -> None:
    """Call-frame information: one FDE per function with the exact pc range, and the
    gcc -O0 prologue/epilogue CFI rules (CFA rsp+8 -> rbp+16 -> rbp, restored at return)."""
    dump = run_readelf(obj, "--debug-dump=frames")
    cies = sum(1 for line in dump.splitlines() if " CIE" in line)
    if cies == 0:
        fail(tid, "no CIE in .debug_frame")
    funcs = frame_syms(obj)
    blocks = fde_blocks(dump)
    if len(blocks) != len(funcs):
        fail(tid, "expected %d FDEs (one per function), found %d" % (len(funcs), len(blocks)))
        return
    by_start = {start: (end, ops) for start, end, ops in blocks}
    for name, val, size in sorted(funcs):
        if val not in by_start:
            fail(tid, "no FDE covers function %s (0x%x + %d)" % (name, val, size))
            continue
        end, ops = by_start[val]
        if end - val != size:
            fail(tid, "FDE pc range 0x%x..0x%x does not match function %s (0x%x + %d)"
                 % (val, end, name, val, size))
        # CFA rule after each prologue step: on entry rsp+8; after push rbp rsp+16 with
        # rbp saved at cfa-16; after mov rsp,rbp the CFA register becomes rbp.
        want = [("advance_loc", "1"), ("def_cfa_offset", "16"),
                ("offset", "r6 (rbp) at cfa-16"), ("advance_loc", "3"),
                ("def_cfa_register", "r6 (rbp)")]
        got = ops[:len(want)]
        if not (len(got) == len(want) and all(
                g[0] == w[0] and g[1].startswith(w[1]) for g, w in zip(got, want))):
            fail(tid, "function %s: prologue CFI sequence is %s" % (name, got))
        if not any(o == "restore" and a.startswith("r6")
                   and ops[i + 1][0] == "def_cfa" and ops[i + 1][1].startswith("r7")
                   for i, (o, a) in enumerate(ops[:-1])):
            fail(tid, "function %s: no epilogue CFI restore (restore rbp + def_cfa rsp+8)"
                 % name)


def gdb_batch(exe: Path, cmds: list) -> str:
    """Run gdb in batch mode; returns its output (raises on gdb failure). The commands
    go through a script file in the work directory: with `-x /dev/stdin` the debuggee
    shares that stdin, and a failing command aborts the whole batch."""
    script = WORK / "gdb-cmds"
    script.write_text("set confirm off\nset pagination off\n" +
                      "".join(c + "\n" for c in cmds))
    p = subprocess.run(["gdb", "--batch", "-q", "-x", str(script), str(exe)],
                       capture_output=True, text=True, timeout=120)
    if p.returncode != 0:
        raise RuntimeError("gdb exited %d: %s%s" % (p.returncode, p.stdout[-300:], p.stderr[-300:]))
    return p.stdout


def check_gdb(tid: str, exe: Path, src: Path, func: str) -> None:
    """With gdb: a breakpoint on a function called by main lands on the first statement,
    the prologue is unwind-safe (bt after stepi), and finish returns to the caller.
    (main itself is the outermost frame here — our crt1 _start carries no CFI — so the
    subject must be a callee for bt/finish to be meaningful.)"""
    out = gdb_batch(exe, [
        "break %s" % func, "run",
        "info line *$pc",          # first statement of the function, not its opening brace
        "delete 1",                # clear the post-prologue breakpoint before finish
        "break *%s" % func, "run", "bt",   # exact-address breakpoint + backtrace
        "stepi 4", "bt",           # unwind from inside the prologue
        "finish", "frame",         # return to the caller and show the caller frame
    ])
    if "Breakpoint 1," not in out:
        fail(tid, "gdb did not stop at a breakpoint on %s" % func)
    if "line" in out and re.search(r"line \d+", out) is None:
        fail(tid, "gdb info line produced no line number")
    if "#0" not in out or "#1" not in out:
        fail(tid, "gdb backtrace does not show callee and caller frames")
    if ("Run till exit from" not in out and "Value returned" not in out
            and not re.search(r"#0\s+0x[0-9a-fA-F]+\s+in\s+main\s*\(", out)):
        fail(tid, "gdb finish did not return from %s" % func)


def check_gdb_link(tid: str, objs: list, exe: Path) -> None:
    """Link two -g objects and verify the merged debug sections: every FDE's CIE pointer
    was resolved to the offset of a CIE in the final section (the linker concatenates
    the per-object .debug_frame contributions, so there is one CIE per contribution),
    and each compile unit references its own contribution — CU names, stmt_list and
    abbrev offsets must be distinct, and both subprogram names must survive."""
    dump = run_readelf(exe, "--debug-dump=info")
    cus = dump.count("DW_TAG_compile_unit")
    if cus != 2:
        fail(tid, "expected 2 compile units after linking, found %d" % cus)
    names = set(re.findall(r"DW_AT_name\s*:.*?(?:indirect string, offset: \S+):\s*(\S+)", dump))
    names |= set(re.findall(r"DW_AT_name\s*:\s*(\S+)", dump))
    for want in ("link-a.c", "link-b.c", "twice", "main"):
        if not any(n == want or n.endswith("/" + want) for n in names):
            fail(tid, "linked .debug_info lost name %r (unrelocated strp/sec_offset?)" % want)
    stmts = set(re.findall(r"DW_AT_stmt_list\s*:\s*(?:offset:\s*)?(0x[0-9a-fA-F]+|\d+)", dump))
    if len(stmts) != 2:
        fail(tid, "the two compile units share stmt_list %r (unrelocated DW_AT_stmt_list)" % sorted(stmts))
    abbs = set(re.findall(r"Abbrev Offset:\s*(0x[0-9a-fA-F]+|\d+)", dump))
    if len(abbs) != 2:
        fail(tid, "the two compile units share abbrev offset %r (unrelocated debug_abbrev_offset)" % sorted(abbs))
    frames = run_readelf(exe, "--debug-dump=frames")
    cie_offs = set()
    for line in frames.splitlines():
        m = re.match(r"^([0-9a-fA-F]+) [0-9a-fA-F]+ [0-9a-fA-F]+ CIE", line)
        if m:
            cie_offs.add(int(m.group(1), 16))
    if not cie_offs:
        fail(tid, "linked executable has no CIE in .debug_frame")
    fdes = 0
    for line in frames.splitlines():
        m = re.search(r"FDE cie=([0-9a-fA-F]+)", line)
        if m:
            fdes += 1
            if int(m.group(1), 16) not in cie_offs:
                fail(tid, "FDE CIE pointer 0x%s not resolved to a CIE offset" % m.group(1))
    if fdes < len(objs):
        fail(tid, "linked executable has %d FDEs for %d objects" % (fdes, len(objs)))
    # with gdb: a breakpoint on the second file's function must resolve to it
    if shutil.which("gdb") is not None:
        try:
            out = gdb_batch(exe, ["break main", "run", "info line *$pc"])
            if "link-b.c" not in out:
                fail(tid, "gdb break main did not resolve to link-b.c (CU name/stmt_list wrong?)")
        except Exception as exc:  # noqa: BLE001
            fail(tid, "gdb: %s" % exc)


def main() -> int:
    if not CC.exists():
        print("c23cc is not built: %s is missing" % CC)
        return 1
    if WORK.exists():
        shutil.rmtree(WORK)
    WORK.mkdir(parents=True)
    have_gdb = shutil.which("gdb") is not None
    tests = sorted(p for p in TESTS.glob("*.c"))
    checked = 0
    for src in tests:
        tid = src.stem
        obj = WORK / (tid + ".o")
        asm = WORK / (tid + ".s")
        r = subprocess.run([str(CC)] + INC_FLAGS + ["-g", "-c", str(src), "-o", str(obj)],
                           capture_output=True, text=True)
        if r.returncode != 0:
            fail(tid, "compilation with -g failed: %s" % r.stderr[-300:])
            continue
        r = subprocess.run([str(CC)] + INC_FLAGS + ["-g", "-S", str(src), "-o", str(asm)],
                           capture_output=True, text=True)
        if r.returncode != 0:
            fail(tid, "assembly with -g failed: %s" % r.stderr[-300:])
            continue
        secs = run(["readelf", "-S", str(obj)])
        for s in (".debug_line", ".debug_info", ".debug_abbrev", ".debug_str", ".debug_aranges",
                  ".debug_frame"):
            if s not in secs:
                fail(tid, "section %s is missing" % s)
        check_info(tid, obj, src)
        check_line(tid, obj, asm.read_text())
        check_frames(tid, obj)
        checked += 1
    # gdb checks on a linked executable (skipped when gdb or the libc sysroot is absent)
    have_libc = (ROOT / "build" / "sysroot" / "lib" / "libc.a").exists() or \
        (ROOT / "build" / "sysroot" / "lib" / "libc.so").exists()
    if have_gdb and have_libc and tests:
        src0 = tests[0]
        exe = WORK / (src0.stem + ".exe")
        r = subprocess.run([str(CC)] + INC_FLAGS + ["-g", str(src0), "-o", exe],
                           capture_output=True, text=True)
        if r.returncode != 0:
            fail(src0.stem, "link with -g failed: %s" % r.stderr[-200:])
        else:
            try:
                check_gdb(src0.stem, exe, src0, "add")  # a callee of main (t01_line_basic)
            except Exception as e:  # noqa: BLE001
                fail("gdb", str(e))
    # two -g objects linked together: merged .debug_frame with one CIE
    if have_libc:
        try:
            a = WORK / "link-a.c"; b = WORK / "link-b.c"
            a.write_text("int twice(int x) { return 2 * x; }\n")
            b.write_text("extern int twice(int x);\nint main(void) { return twice(21) != 42; }\n")
            objs = []
            for i, s in enumerate((a, b)):
                o = WORK / ("link-%d.o" % i)
                r = subprocess.run([str(CC)] + INC_FLAGS + ["-g", "-c", str(s), "-o", o],
                                   capture_output=True, text=True)
                if r.returncode != 0:
                    fail("link-two-objects", "compile failed: %s" % r.stderr[-200:])
                    objs = None
                    break
                objs.append(o)
            if objs:
                exe = WORK / "link-two.exe"
                r = subprocess.run([str(CC), "-g"] + [str(o) for o in objs] + ["-o", exe],
                                   capture_output=True, text=True)
                if r.returncode != 0:
                    fail("link-two-objects", "link failed: %s" % r.stderr[-200:])
                else:
                    check_gdb_link("link-two-objects", objs, exe)
        except Exception as e:  # noqa: BLE001
            fail("link-two-objects", str(e))
    out = {
        "tool": "check_dwarf",
        "tests_checked": checked,
        "gdb_checks": "skipped (gdb not installed)" if not have_gdb else "run",
        "failures": failures,
        "ok": not failures,
    }
    print(json.dumps(out, indent=1))
    return 0 if not failures else 1


if __name__ == "__main__":
    sys.exit(main())
