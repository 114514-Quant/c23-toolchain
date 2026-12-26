#!/usr/bin/env python3
"""p3_dbg_check.py — verify compiler-side DWARF debug info (task L3-DBG2-CG).

For every C program in tests/dbg/ the script:
  1. compiles it with `c23cc -g -O0`, runs it and compares stdout with the
     expected output in the file's `/* EXPECT: ... */` comment,
  2. checks the DIEs with `readelf --debug-dump=info` against per-file
     expectations (base types with gcc names/sizes/encodings, breg
     locations, formal parameters, arrays with subranges, struct/union
     members, enum enumerators, bit-fields, TLS location forms),
  3. checks the stack-realigned test (t11): its locals must hang off the
     realigned frame's base register (breg != 6 = rbp),
  4. checks that compiling WITHOUT -g produces no .debug_info at all,
  5. compiles t12-opt.c a second time with `-g -O2`: the program must still
     print the right values and the promoted locals must stay in the debug
     info WITHOUT a location (optimized out) while globals keep theirs,
  6. when a reference toolchain (gcc + gdb) is installed, cross-checks
     `gdb -batch -ex 'info locals'/'print'/'ptype'` answers between our
     binary and a gcc -g -O0 reference build (skipped, with a note,
     otherwise).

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
TESTS = ROOT / "tests" / "dbg"
WORK = ROOT / "build" / "p3-dbg"

failures = []
notes = []


def check(tid, ok, what):
    if not ok:
        failures.append({"test": tid, "problem": what})


def run(cmd):
    return subprocess.run([str(c) for c in cmd], capture_output=True, text=True)


# ---------------------------------------------------------------------------
# per-file DIE expectations: each entry is a regex that must occur in the
# `readelf --debug-dump=info` dump of the -g -O0 binary
# ---------------------------------------------------------------------------
EXPECT = {
    "t01-scalars.c": [
        r"DW_TAG_base_type", r"DW_AT_name.*: int", r"DW_AT_byte_size.*: 4",
        r"DW_AT_encoding.*5", r"DW_AT_name.*: char", r"DW_AT_byte_size.*: 1",
        r"DW_AT_encoding.*6", r"DW_AT_name.*: signed char",
        r"DW_AT_name.*: unsigned char", r"DW_AT_encoding.*8",
        r"DW_AT_name.*: short int", r"DW_AT_byte_size.*: 2",
        r"DW_AT_name.*: long int", r"DW_AT_byte_size.*: 8",
        r"DW_AT_name.*: unsigned int", r"DW_AT_encoding.*7",
        r"DW_AT_name.*: float", r"DW_AT_name.*: double",
        r"DW_AT_name.*: _Bool", r"DW_AT_encoding.*2",
        r"DW_OP_breg6", r"DW_AT_location",
    ],
    "t02-args.c": [
        r"DW_TAG_subprogram", r"DW_AT_name.*: add3", r"DW_AT_name.*: mix",
        r"DW_AT_name.*: main", r"DW_TAG_formal_parameter",
        r"DW_AT_name.*: a", r"DW_AT_name.*: b", r"DW_AT_name.*: c",
        r"DW_AT_name.*: x", r"DW_AT_name.*: n", r"DW_AT_prototyped",
        r"DW_TAG_subroutine_type", r"DW_OP_breg6|DW_OP_fbreg",
    ],
    "t03-arrays.c": [
        r"DW_TAG_array_type", r"DW_TAG_subrange_type",
        r"DW_AT_upper_bound.*: 3", r"DW_AT_upper_bound.*: 1",
        r"DW_AT_upper_bound.*: 2", r"DW_AT_upper_bound.*: 5",
        r"DW_AT_name.*: a", r"DW_AT_name.*: msg", r"DW_AT_name.*: m",
    ],
    "t04-struct.c": [
        r"DW_TAG_structure_type", r"DW_AT_name.*: Outer",
        r"DW_AT_byte_size.*: 16", r"DW_AT_name.*: Inner",
        r"DW_AT_byte_size.*: 8", r"DW_TAG_member",
        r"DW_AT_name.*: in", r"DW_AT_name.*: tag", r"DW_AT_name.*: name",
        r"DW_AT_data_member_location", r"DW_TAG_pointer_type",
    ],
    "t05-union.c": [
        r"DW_TAG_union_type", r"DW_AT_name.*: Val",
        r"DW_AT_byte_size.*: 4", r"DW_TAG_member",
        r"DW_AT_name.*: i", r"DW_AT_name.*: u", r"DW_AT_name.*: bytes",
        r"DW_AT_data_member_location",
    ],
    "t06-enum.c": [
        r"DW_TAG_enumeration_type", r"DW_AT_name.*: Color",
        r"DW_TAG_enumerator", r"DW_AT_name.*: RED",
        r"DW_AT_name.*: GREEN", r"DW_AT_name.*: BLUE",
        r"DW_AT_const_value.*: 0", r"DW_AT_const_value.*: 10",
        r"DW_AT_const_value.*: 11",
    ],
    "t07-tls.c": [
        r"DW_TAG_variable", r"DW_AT_name.*: tl", r"DW_AT_name.*: stl",
        r"DW_AT_external", r"DW_OP_const8u",
        r"DW_OP_GNU_push_tls_address|DW_OP_form_tls_address",
    ],
    "t08-static.c": [
        r"DW_TAG_variable", r"DW_AT_name.*: fileScoped",
        r"DW_AT_name.*: n$", r"DW_AT_name.*: bump",
    ],
    "t09-pointers.c": [
        r"DW_TAG_pointer_type", r"DW_AT_byte_size.*: 8",
        r"DW_TAG_const_type", r"DW_TAG_volatile_type",
        r"DW_AT_name.*: p", r"DW_AT_name.*: pp", r"DW_AT_name.*: cs",
        r"DW_AT_name.*: cp", r"DW_AT_name.*: vi", r"DW_AT_name.*: g",
    ],
    "t10-funcptr.c": [
        r"DW_TAG_pointer_type", r"DW_TAG_subroutine_type",
        r"DW_AT_prototyped", r"DW_TAG_formal_parameter",
        r"DW_AT_name.*: fp", r"DW_AT_name.*: inc",
    ],
    "t12-opt.c": [
        r"DW_AT_name.*: a", r"DW_AT_name.*: b", r"DW_AT_name.*: c",
        r"DW_AT_name.*: g", r"DW_OP_addr",
    ],
    "t13-bitfield.c": [
        r"DW_TAG_structure_type", r"DW_AT_name.*: bf",
        r"DW_AT_byte_size.*: 16", r"DW_AT_data_bit_offset.*: 0",
        r"DW_AT_bit_size.*: 3", r"DW_AT_data_bit_offset.*: 3",
        r"DW_AT_bit_size.*: 5", r"DW_AT_data_bit_offset.*: 64",
        r"DW_AT_bit_size.*: 33",
    ],
    "t14-static2.c": [
        r"DW_AT_name.*: n$", r"DW_AT_name.*: deep$", r"DW_AT_name.*: arr$",
        r"DW_AT_name.*: p$", r"DW_TAG_structure_type", r"DW_AT_name.*: P$",
        r"DW_AT_name.*: x$", r"DW_AT_name.*: y$",
    ],
    "t15-hdrstatic.c": [
        r"DW_AT_name.*: hits$", r"DW_AT_name.*: hcount$", r"DW_AT_name.*: mid$",
    ],
    # L3-DBG3-DIE (F1): C11 anonymous struct/union members surface as unnamed
    # DW_TAG_member DIEs whose DW_AT_type is the anonymous record
    "t16-anon.c": [
        r"DW_TAG_structure_type", r"DW_AT_name.*: Outer",
        r"DW_TAG_union_type", r"DW_TAG_member",
        r"DW_AT_data_member_location",
    ],
    # L3-DBG3-DIE (F2): VLA locals — slot + deref location, DW_AT_count
    # subrange fed by the artificial length variable
    "t17-vla.c": [
        r"DW_TAG_array_type", r"DW_TAG_subrange_type", r"DW_AT_count",
        r"DW_OP_deref", r"DW_AT_artificial", r"__vla_count",
    ],
    # L3-DBG3-DIE (O1): internal-linkage subprograms
    "t19-static-fn.c": [
        r"DW_TAG_subprogram", r"DW_AT_name.*: helper",
        r"DW_AT_name.*: main", r"DW_AT_external",
    ],
    # t18-typedef.c: regression only — O2 typedef DIEs are blocked (see the
    # task report), so no DW_TAG_typedef expectation here yet

    # L3-DBG3-TYPEDEF2: DW_TAG_typedef DIEs (name + DW_AT_type), objects and
    # subprogram types declared through a typedef name point at them
    "t20-typedef2.c": [
        r"DW_TAG_typedef", r"DW_AT_name.*: my_size", r"DW_AT_name.*: my_off",
        r"DW_AT_name.*: Pt", r"DW_AT_name.*: op_t", r"DW_AT_name.*: c_size",
    ],
    "t21-typedef-shadow.c": [
        r"DW_TAG_typedef", r"DW_AT_name.*: T",
    ],
}


# gdb cross-check probes against a gcc -g -O0 reference build:
#   file -> list of (breakpoint, [gdb commands]); the breakpoint is a
#   function name, or None for "the line of the last printf in the file"
#   (where every local is initialized).  Only run when gdb AND gcc exist.
GDB_PROBES = {
    "t01-scalars.c": [(None, ["info locals", "print i", "print d", "print b"])],
    "t02-args.c": [("add3", ["info args", "print a", "print b", "print c"]),
                   (None, ["info locals"])],
    "t03-arrays.c": [(None, ["print a", "print m", "print msg", "ptype m"])],
    "t04-struct.c": [(None, ["print o.in.x", "print o.tag", "ptype o",
                            "ptype struct Inner"])],
    "t05-union.c": [(None, ["print u.i", "print t.v.u", "print t.kind",
                            "ptype u", "ptype t"])],
    "t06-enum.c": [("pick", ["info args", "print n"]),
                   (None, ["print c", "ptype c"])],
    # t07-tls.c is NOT probed with gdb: reading TLS variables in a static
    # executable needs libthread_db, which a static binary does not carry —
    # gdb reports "Cannot find thread-local variables on this target" even
    # for a gcc -static -g build.  This is a gdb limitation, not a DWARF
    # problem; the TLS DIEs are already checked by the readelf layer above.
    "t08-static.c": [("bump", ["print n", "print fileScoped"]),
                     (None, ["print fileScoped", "print bump::n"])],
    "t09-pointer.c": [(None, ["print p", "print *p", "print g", "ptype p"])],
    "t10-funcptr.c": [(None, ["print fp", "ptype fp"])],
    "t12-opt.c": [(None, ["print a", "print b", "print c", "print g"])],
    "t14-static2.c": [("fa", ["print n"]),
                      ("fb", ["print n"]),
                      ("t14-static2.c:12", ["print deep"]),
                      ("agg", ["print arr", "print p", "ptype p"])],

    "t20-typedef2.c": [
        (None, ["print s", "print o", "whatis s", "whatis o", "ptype s",
                "ptype o", "print p.x", "ptype p", "whatis f", "ptype f",
                "print f(4)", "print twice(s)", "print r.sz", "ptype r",
                "print gsize", "print gconst"]),
    ],
    # t21: breakpoint is the last printf line (inside the block), where
    # every probed variable is initialized — `break main` would stop before
    # the assignments and compare uninitialized stack bytes.  `print p` is
    # NOT probed: the rendered pointee cast is a documented divergence
    # (gcc shows `(U *)`, we keep the structural pointee), so only `ptype p`
    # (identical on both sides) is compared; the readelf layer asserts the
    # pointer DIE's pointee is the base type, not a typedef.
    "t21-typedef-shadow.c": [
        (None, ["print b", "whatis b", "ptype b", "print c", "whatis c",
                "print g", "whatis g", "ptype p"]),
    ],
}


def expect_value(src):
    m = re.search(r"/\*\s*EXPECT:\s*(.*?)\s*\*/", src, re.S)
    return m.group(1) if m else None


def last_printf_line(src):
    line = 0
    for i, l in enumerate(Path(src).read_text().splitlines(), 1):
        if "printf" in l:
            line = i
    return line


def die_blocks(info_out):
    """Split `readelf --debug-dump=info` output into (off, level, tag, attrs)."""
    dies = []
    cur = None
    for line in info_out.splitlines():
        m = re.match(r"\s*<(\d+)><([0-9a-f]+)>: Abbrev Number: \d+ \((DW_TAG_\w+)\)",
                     line)
        if m:
            cur = {"level": int(m.group(1)), "off": int(m.group(2), 16),
                   "tag": m.group(3), "attrs": {}}
            dies.append(cur)
            continue
        m = re.match(r"\s*<[0-9a-f]+>\s+DW_AT_(\w+)\s*:\s*(.*)", line)
        if m and cur is not None:
            cur["attrs"][m.group(1)] = m.group(2).strip()
    return dies


def die_by_off(dies, off):
    """The DIE at unit offset `off` (to follow DW_FORM_ref4 type refs)."""
    for d in dies:
        if d.get("off") == off:
            return d
    return None


def kids_of(dies, die):
    """The direct children (level+1) of `die` in document order."""
    i = dies.index(die)
    lvl = dies[i]["level"]
    out = []
    for d in dies[i + 1:]:
        if d["level"] <= lvl:
            break
        if d["level"] == lvl + 1:
            out.append(d)
    return out


def type_ref(die, attr):
    """The unit offset a DW_FORM_ref4 `attr` of `die` points at, or None."""
    m = re.search(r"<0x([0-9a-f]+)>", die["attrs"].get(attr, ""))
    return int(m.group(1), 16) if m else None


def attr_name(v):
    """DW_AT_name value: '(indirect string, offset: 0x..): bits' -> 'bits'."""
    m = re.search(r":\s*([^:]+)$", v)
    return m.group(1).strip() if m else v.strip()


def gdb_batch(binary, brk, cmds, src=None):
    argv = ["gdb", "-batch"]
    if brk:
        argv += ["-ex", "break %s" % brk]
    elif src is not None:
        argv += ["-ex", "break %s:%d" % (src, last_printf_line(src))]
    argv += ["-ex", "run"]
    for c in cmds:
        argv += ["-ex", c]
    argv.append(str(binary))
    r = run(argv)
    return r.stdout + r.stderr


def norm_gdb(out):
    """Normalize gdb output for comparison: drop banners, hex addresses and
    whitespace so two compilers' answers can be diffed."""
    keep = []
    for line in out.splitlines():
        line = line.strip()
        if not line or line.startswith(("Breakpoint", "Reading", "Loaded",
                                        "[Thread", "Run till", "warning:",
                                        "GNU", "License", "This is free",
                                        "There is NO", 'Type "', "For bug",
                                        "Find the GDB",
                                        "Using host libthread_db",
                                        "Make breakpoint pending",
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
        notes.append("gdb/gcc not installed: the gdb info-locals/print/ptype "
                     "cross-check against a gcc -g -O0 reference is skipped "
                     "(the readelf DIE checks below are the active gate)")

    for src in files:
        tid = src.name
        text = src.read_text()
        want = expect_value(text)
        exe = Path(WORK) / src.stem
        r = run([CC, "-g", "-O0", src, "-o", exe])
        check(tid, r.returncode == 0,
              "c23cc -g -O0 failed: %s" % (r.stderr.strip()[-300:] or r.stdout.strip()[-300:]))
        if r.returncode != 0:
            continue

        # 1. run it and compare stdout with the EXPECT comment
        rr = run([exe])
        check(tid, rr.returncode == 0, "program exited with %d" % rr.returncode)
        if want is not None:
            got = " ".join(rr.stdout.split())
            check(tid, got == want, "output %r != expected %r" % (got, want))

        # 2. readelf DIE expectations
        info = run(["readelf", "--debug-dump=info", exe])
        out = info.stdout + info.stderr
        check(tid, info.returncode == 0, "readelf --debug-dump=info failed")
        check(tid, not re.search(r"does not exist|not zero terminated|Unable to",
                                 info.stderr),
              "readelf complained: %s" % info.stderr.strip()[:200])
        for pat in EXPECT.get(tid, []):
            check(tid, re.search(pat, out, re.M) is not None,
                  "expected pattern %r not in .debug_info dump" % pat)

        # 2a. L3-DBG3-DIE (F3): DW_AT_comp_dir must be the absolute compile-time
        #     working directory (gcc parity), never the "." placeholder
        m_cd = re.search(r"DW_AT_comp_dir\s*:\s*(.*)", out)
        check(tid, m_cd is not None and re.search(r":\s*/", m_cd.group(1)) is not None,
              "DW_AT_comp_dir must be an absolute path, got %r"
              % (m_cd.group(1) if m_cd else None))

        # 2b. block-scope static locals: the DIE must use the SOURCE name and be
        #     nested inside the declaring function's subprogram DIE (gcc layout)
        if src.name == "t08-static.c":
            dies = die_blocks(out)
            subs = [d for d in dies if d["tag"] == "DW_TAG_subprogram"
                    and attr_name(d["attrs"].get("name", "")) == "bump"]
            check(tid, len(subs) == 1, "t08: subprogram `bump` not found")
            if len(subs) == 1:
                i = dies.index(subs[0])
                lvl = dies[i]["level"]
                kids = []
                for d in dies[i + 1:]:
                    if d["level"] <= lvl:
                        break
                    if d["level"] == lvl + 1:
                        kids.append(d)
                vnames = [attr_name(d["attrs"].get("name", "")) for d in kids
                          if d["tag"] == "DW_TAG_variable"]
                if "n" not in vnames:
                    check(tid, False,
                          "t08: block-scope static `n` not nested under `bump` "
                          "(variable children: %r)" % vnames)
            check(tid, re.search(r"DW_AT_name.*: n\.1", out) is None,
                  "t08: mangled name `n.1` still used as a DW_AT_name")

        # 2c. t14 negative case: `noStatic` has no static locals and must not
        #     pick up any other function's static-local DIEs
        if src.name == "t14-static2.c":
            dies = die_blocks(out)
            subs = [d for d in dies if d["tag"] == "DW_TAG_subprogram"
                    and attr_name(d["attrs"].get("name", "")) == "noStatic"]
            check(tid, len(subs) == 1, "t14: subprogram `noStatic` not found")
            if len(subs) == 1:
                i = dies.index(subs[0])
                lvl = dies[i]["level"]
                kids = []
                for d in dies[i + 1:]:
                    if d["level"] <= lvl:
                        break
                    if d["level"] == lvl + 1:
                        kids.append(d)
                vnames = [attr_name(d["attrs"].get("name", "")) for d in kids
                          if d["tag"] == "DW_TAG_variable"]
                if set(vnames) & {"n", "deep", "arr", "p"}:
                    check(tid, False,
                          "t14: `noStatic` picked up a foreign static local: %r"
                          % vnames)

        # 2d. t15: a block-scope static defined in a HEADER must nest under the
        #     header's own function (owner matched by file+line), never under a
        #     main-file function whose line numbers overlap the header's range
        if src.name == "t15-hdrstatic.c":
            dies = die_blocks(out)
            for fn, want, forbid in (("hcount", {"hits"}, set()),
                                     ("mid", set(), {"hits"})):
                subs = [d for d in dies if d["tag"] == "DW_TAG_subprogram"
                        and attr_name(d["attrs"].get("name", "")) == fn]
                check(tid, len(subs) == 1, "t15: subprogram `%s` not found" % fn)
                if len(subs) == 1:
                    i = dies.index(subs[0])
                    lvl = dies[i]["level"]
                    kids = []
                    for d in dies[i + 1:]:
                        if d["level"] <= lvl:
                            break
                        if d["level"] == lvl + 1:
                            kids.append(d)
                    vnames = [attr_name(d["attrs"].get("name", "")) for d in kids
                              if d["tag"] == "DW_TAG_variable"]
                    if not want <= set(vnames) or set(vnames) & forbid:
                        check(tid, False,
                              "t15: `%s` variable children %r (want %r, "
                              "forbid %r)" % (fn, vnames, sorted(want),
                                              sorted(forbid)))

        # 2e. t16: the anonymous union member of struct Outer must be an unnamed
        #     DW_TAG_member whose DW_AT_type is the union DIE, and the union
        #     must in turn carry an unnamed member whose type is the anonymous
        #     struct exposing the named members a and b (multi-level nesting)
        if tid == "t16-anon.c":
            dies = die_blocks(out)
            outer = [d for d in dies if d["tag"] == "DW_TAG_structure_type"
                     and attr_name(d["attrs"].get("name", "")) == "Outer"]
            check(tid, len(outer) == 1, "t16: struct Outer DIE not found")
            if len(outer) == 1:
                anon = [d for d in kids_of(dies, outer[0])
                        if d["tag"] == "DW_TAG_member" and "name" not in d["attrs"]]
                check(tid, len(anon) == 1,
                      "t16: Outer needs exactly one unnamed member (the "
                      "anonymous union), got %d" % len(anon))
                ok = False
                if anon:
                    uni = die_by_off(dies, type_ref(anon[0], "type") or -1)
                    ok = uni is not None and uni["tag"] == "DW_TAG_union_type"
                    if ok:
                        uanon = [d for d in kids_of(dies, uni)
                                 if d["tag"] == "DW_TAG_member"
                                 and "name" not in d["attrs"]]
                        ok = False
                        for d in uanon:
                            st = die_by_off(dies, type_ref(d, "type") or -1)
                            if st is not None and st["tag"] == "DW_TAG_structure_type":
                                names = {attr_name(k["attrs"]["name"])
                                         for k in kids_of(dies, st)
                                         if "name" in k["attrs"]}
                                ok = {"a", "b"} <= names
                check(tid, ok, "t16: anonymous union/struct member chain broken")

        # 2f. t17: the VLA variable's location must be slot + DW_OP_deref (the
        #     slot holds the array's address) and its subrange must carry
        #     DW_AT_count fed by the artificial __vla_count variable
        if src.name == "t17-vla.c":
            dies = die_blocks(out)
            va = [d for d in dies if d["tag"] == "DW_TAG_variable"
                  and d["attrs"].get("name", "").endswith(": a")]
            check(tid, bool(va) and "DW_OP_deref" in va[0]["attrs"].get("location", ""),
                  "t17: VLA `a` location must be slot load + DW_OP_deref")
            ok_cnt = any(d["tag"] == "DW_TAG_variable"
                         and "__vla_count" in d["attrs"].get("name", "")
                         and "artificial" in d["attrs"] for d in dies)
            check(tid, ok_cnt, "t17: artificial __vla_count variable missing")
            ok_sub = any(d["tag"] == "DW_TAG_subrange_type"
                         and "count" in d["attrs"] for d in dies)
            check(tid, ok_sub, "t17: VLA subrange must carry DW_AT_count")

        # 2g. t19: internal-linkage subprograms must not carry DW_AT_external
        if tid == "t19-static-fn.c":
            dies = die_blocks(out)
            for fn in ("helper", "main"):
                subs = [d for d in dies if d["tag"] == "DW_TAG_subprogram"
                        and attr_name(d["attrs"].get("name", "")) == fn]
                check(tid, len(subs) == 1,
                      "t19: subprogram `%s` not found" % fn)
                if len(subs) == 1:
                    has_ext = "external" in subs[0]["attrs"]
                    want_ext = fn == "main"
                    if has_ext != want_ext:
                        check(tid, False,
                              "t19: `%s` DW_AT_external = %s (want %s)"
                              % (fn, has_ext, want_ext))

        # 2h. L3-DBG3-TYPEDEF2: typedef DIEs, chains, and the DW_AT_type of
        #     objects / subprograms / members declared through a typedef name
        dies = die_blocks(out)

        def td_by_name(dies, nm):
            return [d for d in dies if d["tag"] == "DW_TAG_typedef"
                    and attr_name(d["attrs"].get("name", "")) == nm]

        def die_named(dies, tag, nm):
            return [d for d in dies if d["tag"] == tag
                    and attr_name(d["attrs"].get("name", "")) == nm]

        if tid == "t20-typedef2.c":
            # chain: my_off -> (typedef hops) -> base type "long unsigned int"
            # (my_size may legitimately chain through the libc's size_t typedef)
            ok = False
            t1 = td_by_name(dies, "my_off")
            if t1:
                d = die_by_off(dies, type_ref(t1[0], "type") or -1)
                for _ in range(6):
                    if d is None:
                        break
                    if d["tag"] == "DW_TAG_base_type":
                        ok = attr_name(d["attrs"].get("name", "")) == "long unsigned int"
                        break
                    if d["tag"] != "DW_TAG_typedef":
                        break
                    d = die_by_off(dies, type_ref(d, "type") or -1)
            check(tid, ok, "t20: typedef chain my_off->...->base broken")
            # local `my_size s` points at the typedef DIE
            vs = die_named(dies, "DW_TAG_variable", "s")
            ok = bool(vs) and "type" in vs[0]["attrs"]
            if ok:
                td = die_by_off(dies, type_ref(vs[0], "type") or -1)
                ok = (td is not None and td["tag"] == "DW_TAG_typedef"
                      and attr_name(td["attrs"].get("name", "")) == "my_size")
            check(tid, ok, "t20: local `s` does not point at the my_size typedef")
            # subprogram `twice` (typedef return type): its DW_AT_type is the
            # typedef DIE (the subprogram type's return, substituted)
            subp = die_named(dies, "DW_TAG_subprogram", "twice")
            ok = len(subp) == 1 and "type" in subp[0]["attrs"]
            if ok:
                rt = die_by_off(dies, type_ref(subp[0], "type") or -1)
                ok = (rt is not None and rt["tag"] == "DW_TAG_typedef"
                      and attr_name(rt["attrs"].get("name", "")) == "my_size")
            check(tid, ok, "t20: `twice` return type not the my_size typedef")
            # struct Rec members declared through typedefs
            recs = die_named(dies, "DW_TAG_structure_type", "Rec")
            ok = len(recs) == 1
            if ok:
                want = {"sz": "my_size", "p": "Pt"}
                for m in kids_of(dies, recs[0]):
                    if m["tag"] == "DW_TAG_member":
                        nm = attr_name(m["attrs"].get("name", ""))
                        if nm in want:
                            td = die_by_off(dies, type_ref(m, "type") or -1)
                            ok = ok and td is not None \
                                and td["tag"] == "DW_TAG_typedef" \
                                and attr_name(td["attrs"].get("name", "")) == want[nm]
            check(tid, ok, "t20: struct Rec typedef members broken")

        if tid == "t21-typedef-shadow.c":
            # two same-name typedef DIEs (file-scope char T, block-scope int T)
            ts = td_by_name(dies, "T")
            check(tid, len(ts) == 2,
                  "t21: expected two `T` typedef DIEs, got %d" % len(ts))
            tgts = set()
            for t in ts:
                d = die_by_off(dies, type_ref(t, "type") or -1)
                if d is not None:
                    tgts.add((d["tag"], attr_name(d["attrs"].get("name", ""))))
            check(tid, ("DW_TAG_base_type", "char") in tgts
                  and ("DW_TAG_base_type", "int") in tgts,
                  "t21: the two `T` typedefs must target char and int, got %r"
                  % sorted(tgts))
            # `U *p`: the pointer's pointee stays the structural base type
            ps = [d for d in dies if d["tag"] == "DW_TAG_variable"
                  and attr_name(d["attrs"].get("name", "")) == "p"]
            ok = bool(ps) and "type" in ps[0]["attrs"]
            if ok:
                ptr = die_by_off(dies, type_ref(ps[0], "type") or -1)
                ok = ptr is not None and ptr["tag"] == "DW_TAG_pointer_type"
                if ok:
                    pt = die_by_off(dies, type_ref(ptr, "type") or -1)
                    ok = pt is not None and pt["tag"] == "DW_TAG_base_type"
            check(tid, ok,
                  "t21: `U *p` pointee must be the base type, not a typedef")

        # 3. stack-realigned function: locals must use the realigned base
        #    register (breg != 6 = rbp), not plain rbp-relative
        if "t11" in tid:
            bregs = re.findall(r"DW_OP_breg(\d+)", out)
            if not bregs or all(b == "6" for b in bregs):
                check(tid, False,
                      "no realigned base-register location (breg != 6) found")

    # 4. no -g => no .debug_info at all
    plain = Path(WORK) / "t01-nog"
    r = run([CC, "-O0", TESTS / "t01-scalars.c", "-o", plain])
    if r.returncode == 0:
        secs = run(["readelf", "-S", plain]).stdout
        check("no-debug-flag", ".debug_info" not in secs,
              "build without -g must not emit .debug_info")
    else:
        check("no-debug-flag", False, "plain -O0 build failed")

    # 5. -O2: promoted locals stay in the debug info but carry no location
    #    (optimized out); globals keep theirs
    exe2 = Path(WORK) / "t12-opt-O2"
    r2 = run([CC, "-g", "-O2", TESTS / "t12-opt.c", "-o", exe2])
    check("t12-opt-O2", r2.returncode == 0, "-O2 build failed: %s" % r2.stderr.strip()[-200:])
    if r2.returncode == 0:
        rr2 = run([exe2])
        want = expect_value((TESTS / "t12-opt.c").read_text())
        if want is not None:
            got2 = " ".join(rr2.stdout.split())
            check("t12-opt-O2", got2 == want,
                  "-O2 output %r != expected %r" % (got2, want))
        info2 = run(["readelf", "--debug-dump=info", exe2])
        dies = die_blocks(info2.stdout + info2.stderr)
        names = {}
        for d in dies:
            nm = attr_name(d["attrs"].get("name", ""))
            if d["tag"] == "DW_TAG_variable" and nm:
                names.setdefault(nm, []).append(d)
        for v in ("a", "b", "c"):
            vs = names.get(v, [])
            check("t12-opt-O2", len(vs) == 1,
                  "-O2: local %s missing from debug info" % v)
            for d in vs:
                check("t12-opt-O2", "location" not in d["attrs"],
                      "-O2: local %s must have no DW_AT_location (optimized out)" % v)
        gs = names.get("g", [])
        check("t12-opt-O2", len(gs) == 1 and "location" in gs[0]["attrs"],
              "-O2: global g must keep its location")

    # 6. gdb cross-check against a gcc reference build
    if have_gdb and have_gcc:
        for src in files:
            probes = GDB_PROBES.get(src.name)
            if not probes:
                continue
            tid = "gdb:" + src.name
            exe = Path(WORK) / src.stem
            ref = Path(WORK) / (src.stem + "-ref")
            rg = run(["gcc", "-g", "-O0", str(src), "-o", ref])
            check(tid, rg.returncode == 0,
                  "gcc -g -O0 reference build failed: %s" % rg.stderr.strip()[-200:])
            if rg.returncode != 0:
                continue
            any_out = []
            for brk, cmds in probes:
                raw_o = gdb_batch(exe, brk, cmds, str(src))
                raw_t = gdb_batch(ref, brk, cmds, str(src))
                for tag, raw in (("ours", raw_o), ("gcc", raw_t)):
                    miss = re.search(r".*(No line |No symbol ).*", raw)
                    check(tid, miss is None,
                          "gdb breakpoint/symbol missing (%s) for %s: %s"
                          % (tag, cmds, miss.group(0).strip() if miss else ""))
                ours = norm_gdb(raw_o)
                theirs = norm_gdb(raw_t)
                any_out += ours
                check(tid, ours != [],
                      "gdb produced no parseable output for %s" % cmds)
                check(tid, ours == theirs,
                      "gdb answers differ from gcc for %s:\n  ours: %s\n  gcc: %s"
                      % (cmds, ours, theirs))
            # per-file: at least one probe must yield a parsed result line
            check(tid, any_out != [],
                  "no gdb probe produced a parseable result line for %s" % src.name)

    if notes:
        for n in notes:
            print("note: %s" % n)
    if failures:
        for x in failures:
            print("FAIL %s: %s" % (x["test"], x["problem"]))
        print("%d failure(s) over %d files" % (len(failures), len(files)))
        return 1
    print("dbg: %d files, all checks passed" % len(files))
    return 0


if __name__ == "__main__":
    sys.exit(main())
